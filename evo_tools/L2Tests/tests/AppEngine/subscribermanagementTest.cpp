/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

/**
 * @brief L2 component integration tests for
 *        AppEngine/code/subscribermanagement.c.
 *
 * AppEngine subscription-management code and HTTPCLIENT code are compiled
 * as real component code. Only system configuration and HTTP transport
 * boundaries are mocked.
 */

#include "subscribermanagementTest.h"

#include <cstdlib>
#include <cstddef>
#include <cstring>
#include <deque>
#include <string>
#include <utility>
#include <vector>

extern "C" {
#include "appbase.h"
#include "appevent.h"
#include "parental.h"
#include "videoguard.h"
}

using ::testing::_;
using ::testing::DoAll;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::SetArgPointee;
using ::testing::StrEq;

namespace
{
bool g_renewal_listener_called = false;
bool g_subscrmgmt_config_loaded_by_test = false;
bool g_expect_form_header = false;
bool g_http_client_initialized_by_test = false;
SBS_STATUS g_renewal_status = SBS_STATUS_INVALID;
char g_renewal_error_code[64] = {};
char g_activation_code[RENEWAL_ACTIVATION_CODE_LEN] = {};
unsigned g_renewal_listener_count = 0;
RENEWAL_FAILURE_REASON g_renewal_failure_reason = RENEWAL_FAILURE_REASON_NONE;
ULONG g_activation_issued_at = 0;
ULONG g_activation_expires_at = 0;
ULONG g_renewal_description_count = 0;
char g_renewal_first_description_language[RENEWAL_ERROR_LANGUAGE_LEN] = {};
char g_renewal_first_description_text[RENEWAL_ERROR_DESC_LEN] = {};

/* Copy opaque Core payloads while the worker's stack is alive. No private
 * component layout is mirrored; dispatch is explicitly on the event thread. */
class OwnedHttpEvents
{
public:
    STATUS Copy(ULONG event, void *payload, int length)
    {
        EXPECT_GT(length, 0);
        if (payload == NULL || length <= 0)
        {
            return ERROR;
        }
        Entry entry;
        entry.event = event;
        entry.storage.resize(
            (length + sizeof(std::max_align_t) - 1) / sizeof(std::max_align_t));
        std::memcpy(entry.storage.data(), payload, length);
        entries.push_back(std::move(entry));
        return OK;
    }

    size_t Size() const { return entries.size(); }

    void Dispatch(ULONG expected_event)
    {
        ASSERT_EQ(entries.size(), size_t{1});
        Entry entry = std::move(entries.front());
        entries.pop_front();
        ASSERT_EQ(entry.event, expected_event);
        if (entry.event == AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE)
        {
            EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleRenewalHttpResponse(
                entry.event, entry.storage.data()), OK);
        }
        else
        {
            EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleNetworkHttpResponse(
                entry.event, entry.storage.data()), OK);
        }
    }

private:
    struct Entry
    {
        ULONG event;
        std::vector<std::max_align_t> storage;
    };
    std::deque<Entry> entries;
};

SYSTEM_STATUS ReadValidConfigString(
    SYSTEMCONFIG_HANDLE handle,
    const char *section,
    const char *key,
    uint32_t *buffer_length,
    char *buffer);
SYSTEM_STATUS ReadValidConfigInteger(
    SYSTEMCONFIG_HANDLE handle,
    const char *section,
    const char *key,
    uint32_t *value);

void ExpectSubscriberManagementConfigLoad(cmcf_evolutionMock& config_mock)
{
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (g_subscrmgmt_config_loaded_by_test)
    {
        return;
    }

    EXPECT_CALL(config_mock,
        SYSTEMCONFIG_OpenFile(StrEq("subscrmgmt.cfg"), _))
        .Times(1)
        .WillOnce(DoAll(
            SetArgPointee<1>(config_handle),
            Return(SYSTEMCONFIG_STATUS_OK)));
    EXPECT_CALL(config_mock,
        SYSTEMCONFIG_GetStringValue(_, _, _, _, _))
        .Times(9)
        .WillRepeatedly(Invoke(ReadValidConfigString));
    EXPECT_CALL(config_mock,
        SYSTEMCONFIG_GetIntegerValue(_, _, _, _))
        .Times(3)
        .WillRepeatedly(Invoke(ReadValidConfigInteger));
    EXPECT_CALL(config_mock, SYSTEMCONFIG_CloseFile(_))
        .Times(1)
        .WillOnce(Return(SYSTEMCONFIG_STATUS_OK));

    g_subscrmgmt_config_loaded_by_test = true;
    g_expect_form_header = true;
}

void InitializeSubscriberManagementHttpClient(
    mhc_http_wrapperMock& http_mock)
{
    if (!g_http_client_initialized_by_test)
    {
        HTTP_API_ASYNC_Handle_t *queue =
            reinterpret_cast<HTTP_API_ASYNC_Handle_t *>(
                static_cast<uintptr_t>(1));
        HTTP_API_Slist_t *headers =
            reinterpret_cast<HTTP_API_Slist_t *>(
                static_cast<uintptr_t>(2));
        uint32_t max_downloads = 0;

        EXPECT_CALL(http_mock, HTTP_API_Init())
            .Times(1)
            .WillOnce(Return(HTTP_API_E_OK));
        EXPECT_CALL(http_mock, HTTP_API_ASYNC_Init())
            .Times(1)
            .WillOnce(Return(HTTP_API_E_OK));
        EXPECT_CALL(http_mock, HTTP_API_ASYNC_CreateQueue(_, _))
            .Times(1)
            .WillOnce(DoAll(
                SetArgPointee<1>(max_downloads),
                Return(queue)));
        EXPECT_CALL(http_mock, HTTP_API_SlistAppend(NULL, _))
            .Times(1)
            .WillOnce(Return(headers));
    }

    SUBSCRIBERMANAGEMENT_Init();
    g_http_client_initialized_by_test = true;
}

void ExpectLoginFormHeader(mhc_http_wrapperMock& http_mock)
{
    if (g_expect_form_header)
    {
        HTTP_API_Slist_t *form_headers =
            reinterpret_cast<HTTP_API_Slist_t *>(
                static_cast<uintptr_t>(10));
        EXPECT_CALL(http_mock, HTTP_API_SlistAppend(
            NULL, StrEq("Content-Type: application/x-www-form-urlencoded")))
            .Times(1)
            .WillOnce(Return(form_headers));
        g_expect_form_header = false;
    }
}

SYSTEM_STATUS ReadValidConfigString(
    SYSTEMCONFIG_HANDLE handle,
    const char *section,
    const char *key,
    uint32_t *buffer_length,
    char *buffer)
{
    const char *value = NULL;
    size_t capacity = *buffer_length;
    size_t value_length;

    (void)handle;
    (void)section;

    if (std::strcmp(key, "subscrmgmt_server_scheme") == 0)
    {
        value = "https";
    }
    else if (std::strcmp(key, "subscrmgmt_server_name") == 0)
    {
        value = "sbs.example.test";
    }
    else if (std::strcmp(key, "RENEWAL_SSL_CERTIFICATE_PATH") == 0 ||
             std::strcmp(key, "RENEWAL_SSL_CERTIFICATE_INFO") == 0)
    {
        value = "/etc/ssl/sbs.pem";
    }
    else if (std::strcmp(key, "login_authority_username") == 0)
    {
        value = "user name+&";
    }
    else if (std::strcmp(key, "login_authority_password") == 0)
    {
        value = "p@ss=word";
    }
    else if (std::strcmp(key, "login_authority_path") == 0)
    {
        value = "/renewal/login";
    }
    else if (std::strcmp(key, "renewal_activation_code_path") == 0)
    {
        value = "/renewal/activation";
    }
    else if (std::strcmp(key, "network_status_path") == 0)
    {
        value = "/network/status";
    }

    if (value == NULL)
    {
        return SYSTEMCONFIG_STATUS_KEYWORD_INVALID;
    }

    value_length = std::strlen(value);
    if (value_length >= capacity)
    {
        return SYSTEMCONFIG_STATUS_NOT_OK;
    }

    std::memcpy(buffer, value, value_length);
    *buffer_length = static_cast<uint32_t>(value_length);
    return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS ReadValidConfigInteger(
    SYSTEMCONFIG_HANDLE handle,
    const char *section,
    const char *key,
    uint32_t *value)
{
    (void)handle;
    (void)section;

    if (std::strcmp(key, "subscrmgmt_server_portnum") == 0)
    {
        *value = 443;
    }
    else if (std::strcmp(key, "max_retries") == 0)
    {
        *value = 2;
    }
    else if (std::strcmp(key, "request_timeout") == 0)
    {
        *value = 30;
    }
    else
    {
        return SYSTEMCONFIG_STATUS_KEYWORD_INVALID;
    }

    return SYSTEMCONFIG_STATUS_OK;
}

/* The real AppEngine timer wheel runs on the Core time source; give it a
 * monotonically advancing clock so zero-delay deferred work is dispatched. */
void PrepareRealTimerWheel(Core_4_0CommonMock& core_mock,
                           LPS_API_CommonMock& lps_mock,
                           ULONG& clock_value)
{
    ON_CALL(core_mock, APIGetUtcNdsCurrentTime(_))
        .WillByDefault(Invoke([](NDS_TIME *time) {
            std::memset(time, 0, sizeof(*time));
            return OK;
        }));
    ON_CALL(core_mock, APIGetLocalNdsCurrentTime(_))
        .WillByDefault(Invoke([](NDS_TIME *time) {
            std::memset(time, 0, sizeof(*time));
            return OK;
        }));
    ON_CALL(core_mock, APINdsTimeToAnsiTimeType(_, _))
        .WillByDefault(Invoke(
            [&clock_value](const NDS_TIME *, ULONG *time) {
                *time = ++clock_value;
                return OK;
            }));
    ON_CALL(core_mock, APIClearTimerCallback(_))
        .WillByDefault(Return(OK));
    ON_CALL(lps_mock, LPS_API_SecondHandler())
        .WillByDefault(Return(OK));
}
}

static void RenewalListener(SUBSCRIPTION_RENEWAL_EVENT *event)
{
    g_renewal_listener_called = true;
    ++g_renewal_listener_count;
    g_renewal_failure_reason = event->failure_reason;
    g_renewal_status = event->status;
    g_activation_issued_at = event->activation_code_generation_date;
    g_activation_expires_at = event->activation_code_expiry_date;
    std::strncpy(g_renewal_error_code,
                 reinterpret_cast<const char *>(event->error_code),
                 sizeof(g_renewal_error_code) - 1);
    std::strncpy(g_activation_code,
                 reinterpret_cast<const char *>(event->activation_code),
                 sizeof(g_activation_code) - 1);

    /* Descriptions are owned by the component and valid only for this call. */
    g_renewal_description_count = event->error_description_count;
    g_renewal_first_description_language[0] = '\0';
    g_renewal_first_description_text[0] = '\0';
    if (event->error_description != NULL && event->error_description_count > 0)
    {
        std::strncpy(g_renewal_first_description_language,
                     reinterpret_cast<const char *>(
                         event->error_description[0].language),
                     sizeof(g_renewal_first_description_language) - 1);
        std::strncpy(g_renewal_first_description_text,
                     reinterpret_cast<const char *>(
                         event->error_description[0].text),
                     sizeof(g_renewal_first_description_text) - 1);
    }
}

AppEngineSubscriberManagementMultiMock::
    AppEngineSubscriberManagementMultiMock()
    : Core_4_0CommonMock(),
      core_4_0Client_cfgMock(),
      casmCommonMock(),
      LPS_API_CommonMock(),
      cmcf_evolutionMock(),
      mhc_http_wrapperMock(),
      evo_mdmCommonMock(),
      watermarkCommonMock(),
      MH_NOTIFICATION_SERVICESCommonMock(),
      ciscosafecCommonMock()
{
    InstallSafeCPassThroughDefaults();
}

/* The SafeC mock only forwards C calls to gmock; without real behaviour every
 * copy in the component under test would silently become a no-op returning EOK. */
void AppEngineSubscriberManagementMultiMock::InstallSafeCPassThroughDefaults()
{
    ON_CALL(*this, memset_s(_, _, _, _))
        .WillByDefault(Invoke(
            [](void *dest, size_t dmax, int c, size_t n) -> int {
                if (dest == NULL || n > dmax) { return -1; }
                std::memset(dest, c, n);
                return 0;
            }));
    ON_CALL(*this, memzero_s(_, _))
        .WillByDefault(Invoke([](void *dest, size_t dmax) -> int {
            if (dest == NULL) { return -1; }
            std::memset(dest, 0, dmax);
            return 0;
        }));
    ON_CALL(*this, smemzero_s(_, _, _))
        .WillByDefault(Invoke([](void *s, size_t smax, size_t n) -> int {
            if (s == NULL || n > smax) { return -1; }
            std::memset(s, 0, n);
            return 0;
        }));
    ON_CALL(*this, memcpy_s(_, _, _, _))
        .WillByDefault(Invoke(
            [](void *dest, size_t dmax, const void *src, size_t slen) -> int {
                if (dest == NULL || src == NULL || slen > dmax) { return -1; }
                std::memcpy(dest, src, slen);
                return 0;
            }));
    ON_CALL(*this, memcmp_s(_, _, _, _, _))
        .WillByDefault(Invoke(
            [](const void *s1, size_t s1max, const void *s2, size_t n,
               int *diff) -> int {
                if (s1 == NULL || s2 == NULL || diff == NULL || n > s1max)
                {
                    return -1;
                }
                *diff = std::memcmp(s1, s2, n);
                return 0;
            }));
    ON_CALL(*this, strcpy_s(_, _, _))
        .WillByDefault(Invoke(
            [](char *dest, size_t dmax, const char *src) -> int {
                if (dest == NULL || src == NULL || std::strlen(src) >= dmax)
                {
                    return -1;
                }
                std::strcpy(dest, src);
                return 0;
            }));
    ON_CALL(*this, strncpy_s(_, _, _, _))
        .WillByDefault(Invoke(
            [](char *dest, size_t dmax, const char *src, size_t n) -> int {
                size_t length = 0;

                if (dest == NULL || src == NULL || dmax == 0) { return -1; }
                length = std::strlen(src);
                if (length > n) { length = n; }
                if (length >= dmax) { return -1; }
                std::memcpy(dest, src, length);
                dest[length] = '\0';
                return 0;
            }));
    ON_CALL(*this, strcat_s(_, _, _))
        .WillByDefault(Invoke(
            [](char *dest, size_t dmax, const char *src) -> int {
                if (dest == NULL || src == NULL ||
                    (std::strlen(dest) + std::strlen(src)) >= dmax)
                {
                    return -1;
                }
                std::strcat(dest, src);
                return 0;
            }));
    ON_CALL(*this, strcmp_s(_, _, _, _))
        .WillByDefault(Invoke(
            [](const char *s1, size_t s1max, const char *s2,
               int *indicator) -> int {
                if (s1 == NULL || s2 == NULL || indicator == NULL ||
                    s1max == 0)
                {
                    return -1;
                }
                *indicator = std::strcmp(s1, s2);
                return 0;
            }));
    ON_CALL(*this, strncmp_s(_, _, _, _, _))
        .WillByDefault(Invoke(
            [](const char *s1, size_t s1max, const char *s2, size_t n,
               int *indicator) -> int {
                if (s1 == NULL || s2 == NULL || indicator == NULL ||
                    n > s1max)
                {
                    return -1;
                }
                *indicator = std::strncmp(s1, s2, n);
                return 0;
            }));
    ON_CALL(*this, strstr_s(_, _, _, _, _))
        .WillByDefault(Invoke(
            [](char *s1, size_t s1max, const char *s2, size_t s2max,
               char **substring) -> int {
                (void)s1max;
                (void)s2max;
                if (s1 == NULL || s2 == NULL || substring == NULL)
                {
                    return -1;
                }
                *substring = std::strstr(s1, s2);
                return (*substring != NULL) ? 0 : -1;
            }));
    ON_CALL(*this, strnlen_s(_, _))
        .WillByDefault(Invoke([](const char *s, size_t maxsize) -> size_t {
            return (s == NULL) ? 0 : ::strnlen(s, maxsize);
        }));
    ON_CALL(*this, strtok_s(_, _, _, _))
        .WillByDefault(Invoke(
            [](char *s1, size_t *s1max, const char *s2, char **ptr) -> char * {
                (void)s1max;
                return ::strtok_r(s1, s2, ptr);
            }));
}

AppEngineSubscriberManagementMultiMock::
    ~AppEngineSubscriberManagementMultiMock()
{
}

void AppEngineSubscriberManagementTest::SetUp()
{
    g_renewal_listener_called = false;
    g_renewal_listener_count = 0;
    g_renewal_failure_reason = RENEWAL_FAILURE_REASON_NONE;
    g_renewal_status = SBS_STATUS_INVALID;
    g_renewal_error_code[0] = '\0';
    g_activation_code[0] = '\0';
    g_activation_issued_at = 0;
    g_activation_expires_at = 0;
    g_renewal_description_count = 0;
    g_renewal_first_description_language[0] = '\0';
    g_renewal_first_description_text[0] = '\0';
}

void AppEngineSubscriberManagementTest::TearDown()
{
}

cmcf_evolutionMock&
AppEngineSubscriberManagementTest::GetConfigMock()
{
    return GetInstance<AppEngineSubscriberManagementMultiMock>();
}

mhc_http_wrapperMock&
AppEngineSubscriberManagementTest::GetHttpMock()
{
    return GetInstance<AppEngineSubscriberManagementMultiMock>();
}

Core_4_0CommonMock&
AppEngineSubscriberManagementTest::GetCoreMock()
{
    return GetInstance<AppEngineSubscriberManagementMultiMock>();
}

casmCommonMock&
AppEngineSubscriberManagementTest::GetCasmMock()
{
    return GetInstance<AppEngineSubscriberManagementMultiMock>();
}

LPS_API_CommonMock&
AppEngineSubscriberManagementTest::GetLpsMock()
{
    return GetInstance<AppEngineSubscriberManagementMultiMock>();
}

core_4_0Client_cfgMock&
AppEngineSubscriberManagementTest::GetClientCfgMock()
{
    return GetInstance<AppEngineSubscriberManagementMultiMock>();
}

ciscosafecCommonMock&
AppEngineSubscriberManagementTest::GetSafeCMock()
{
    return GetInstance<AppEngineSubscriberManagementMultiMock>();
}

void AppEngineSubscriberManagementTest::CheckActivationResponse(
    const char *response, SBS_STATUS expected_status,
    const char *expected_code)
{
    HTTP_API_ASYNC_Handle_t *queue =
        reinterpret_cast<HTTP_API_ASYNC_Handle_t *>(uintptr_t{1});
    HTTP_API_Handle_t *login =
        reinterpret_cast<HTTP_API_Handle_t *>(uintptr_t{21});
    HTTP_API_Handle_t *activation =
        reinterpret_cast<HTTP_API_Handle_t *>(uintptr_t{22});
    HTTP_API_Slist_t *headers =
        reinterpret_cast<HTTP_API_Slist_t *>(uintptr_t{23});
    const char *token = "{\"access_token\":\"l2-token\"}";
    HTTP_API_ASYNC_NotificationCB_t login_callback = NULL;
    HTTP_API_ASYNC_NotificationCB_t activation_callback = NULL;
    void *login_data = NULL;
    void *activation_data = NULL;
    PL_CA_CARD_CONFIG_EX card_config = {};
    UBYTE card_status = CA_CARD_INVALID;
    ULONG card_id = 0;
    ULONG clock_value = 1000;
    bool card_body_matches = false;
    unsigned inspected_sessions = 0;
    unsigned destroyed_sessions = 0;
    const int allocations =
        std::strstr(response, "\"description\"") != NULL &&
        std::strstr(response, "\"description\":{}") == NULL ? 2 : 1;
    OwnedHttpEvents events;
    EXPECT_CALL(GetCoreMock(), APISendSelfEvent(
        AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, _, _))
        .Times(2)
        .WillRepeatedly(Invoke(&events, &OwnedHttpEvents::Copy));

    /* Use the real Videoguard standby and event paths; never mock AppEngine. */
    EXPECT_EQ(VIDEOGUARD_HandlePassiveStandby(STANDBY_MODE), OK);
    card_config.tag = CA_CARD_CONFIG_TYPE_1;
    card_config.card_config.card_config_type1.card_id = 123456;
    EXPECT_EQ(VIDEOGUARD_PropagateEvent(
                  EV_CA_CARD_CONFIG_EX, &card_config), OK);
    EXPECT_EQ(ENGAPIVideoguardGetCardStatus(&card_status), OK);
    EXPECT_EQ(card_status, CA_CARD_READY);
    EXPECT_EQ(VIDEOGUARD_GetSmartCardID(&card_id), OK);
    EXPECT_EQ(card_id, static_cast<ULONG>(123456));

    PrepareRealTimerWheel(GetCoreMock(), GetLpsMock(), clock_value);
    ASSERT_TRUE(APPBASE_IsSystemTimeAvailable());
    APPBASE_HandlePassiveStandby(SHUTDOWN_MODE);
    EXPECT_CALL(GetCoreMock(), APIGetUtcNdsCurrentTime(_))
        .Times(4)
        .WillRepeatedly(Invoke([](NDS_TIME *time) {
            std::memset(time, 0, sizeof(*time));
            return OK;
        }));
    EXPECT_CALL(GetCoreMock(), APINdsTimeToAnsiTimeType(_, _))
        .Times(4)
        .WillRepeatedly(Invoke(
            [&clock_value](const NDS_TIME *, ULONG *time) {
                *time = ++clock_value;
                return OK;
            }));
    EXPECT_CALL(GetLpsMock(), LPS_API_SecondHandler())
        .Times(2)
        .WillRepeatedly(Return(OK));
    /* The request block is always allocated; a localized error payload adds a
     * second allocation for the description array. */
    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(allocations)
        .WillRepeatedly(Invoke([](size_t size) { return std::malloc(size); }));
    EXPECT_CALL(GetCoreMock(), APIFree(_))
        .Times(allocations)
        .WillRepeatedly(Invoke([](void *memory) { std::free(memory); }));

    ExpectSubscriberManagementConfigLoad(GetConfigMock());
    InitializeSubscriberManagementHttpClient(GetHttpMock());
    ExpectLoginFormHeader(GetHttpMock());
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(2)
        .WillOnce(Return(login))
        .WillOnce(Return(activation));
    /* Option plumbing belongs to the shared HTTP client, not to this flow. */
    EXPECT_CALL(GetHttpMock(), HTTP_API_Setopt(_, _))
        .Times(34)
        .WillRepeatedly(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_SlistAppend(NULL, StrEq("Accept:application/json")))
        .Times(1)
        .WillOnce(Return(headers));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SlistAppend(headers, _))
        .Times(2)
        .WillRepeatedly(Return(headers));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SlistFreeAll(headers))
        .Times(1);
    EXPECT_CALL(GetHttpMock(), HTTP_API_ASYNC_Perform(queue, login, _, _))
        .Times(1)
        .WillOnce(Invoke(
            [&](HTTP_API_ASYNC_Handle_t *, HTTP_API_Handle_t *session,
                HTTP_API_ASYNC_NotificationCB_t callback, void *data) {
                login_callback = callback;
                login_data = data;
                EXPECT_EQ(GetHttpMock().WriteResponseBody(session, token),
                          std::strlen(token));
                return HTTP_API_E_OK;
            }));
    EXPECT_CALL(GetHttpMock(), HTTP_API_ASYNC_Perform(queue, activation, _, _))
        .Times(1)
        .WillOnce(Invoke(
            [&](HTTP_API_ASYNC_Handle_t *, HTTP_API_Handle_t *session,
                HTTP_API_ASYNC_NotificationCB_t callback, void *data) {
                activation_callback = callback;
                activation_data = data;
                card_body_matches =
                    std::strcmp(GetHttpMock().PostBody(session).c_str(),
                                "{\"ScNumber\":\"123456\"}") == 0;
                EXPECT_EQ(GetHttpMock().WriteResponseBody(session, response),
                          std::strlen(response));
                return HTTP_API_E_OK;
            }));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_GetInfo(login, HTTP_API_INFO_RESPONSE_CODE))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *, HTTP_API_Info_t) {
            ++inspected_sessions;
            return HTTP_API_E_OK;
        }));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_GetInfo(activation, HTTP_API_INFO_RESPONSE_CODE))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *, HTTP_API_Info_t) {
            ++inspected_sessions;
            return HTTP_API_E_OK;
        }));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(login))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *) { ++destroyed_sessions; }));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(activation))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *) { ++destroyed_sessions; }));

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListener);
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(login_callback, nullptr);
    GetHttpMock().SetResponseCode(login, 200);
    login_callback(login, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                   HTTP_API_E_OK, login_data);
    EXPECT_EQ(events.Size(), size_t{1});
    EXPECT_EQ(inspected_sessions, 0U);
    EXPECT_EQ(destroyed_sessions, 0U);
    EXPECT_EQ(activation_callback, nullptr);
    EXPECT_EQ(g_renewal_listener_count, 0U);
    events.Dispatch(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    EXPECT_EQ(inspected_sessions, 1U);
    EXPECT_EQ(destroyed_sessions, 1U);
    EXPECT_EQ(activation_callback, nullptr);
    EXPECT_EQ(g_renewal_listener_called, false);
    TIMEUTIL_SecondHandler(0, NULL);
    ASSERT_NE(activation_callback, nullptr);
    EXPECT_EQ(card_body_matches, true);
    GetHttpMock().SetResponseCode(activation, 200);
    activation_callback(activation,
                        HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                        HTTP_API_E_OK, activation_data);
    EXPECT_EQ(events.Size(), size_t{1});
    EXPECT_EQ(inspected_sessions, 1U);
    EXPECT_EQ(destroyed_sessions, 1U);
    EXPECT_EQ(g_renewal_listener_count, 0U);
    events.Dispatch(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    EXPECT_EQ(inspected_sessions, 2U);
    EXPECT_EQ(destroyed_sessions, 2U);
    EXPECT_EQ(g_renewal_listener_called, false);
    TIMEUTIL_SecondHandler(0, NULL);
    EXPECT_EQ(g_renewal_listener_called, true);
    EXPECT_EQ(g_renewal_listener_count, 1U);
    EXPECT_EQ(events.Size(), size_t{0});
    EXPECT_EQ(g_renewal_status, expected_status);
    EXPECT_EQ(std::strcmp(g_renewal_error_code, expected_code), 0);

    ENGAPISubscrMgmtRegisterRenewalCodeListener(NULL);
    APPBASE_HandlePassiveStandby(SHUTDOWN_MODE);
    EXPECT_EQ(VIDEOGUARD_HandlePassiveStandby(SHUTDOWN_MODE), OK);
}

void AppEngineSubscriberManagementTest::CheckLoginAuthorityFailure(
    const char *response, const char *expected_code, bool lose_first_post)
{
    HTTP_API_ASYNC_Handle_t *queue =
        reinterpret_cast<HTTP_API_ASYNC_Handle_t *>(uintptr_t{1});
    HTTP_API_Handle_t *login =
        reinterpret_cast<HTTP_API_Handle_t *>(uintptr_t{41});
    HTTP_API_ASYNC_NotificationCB_t login_callback = NULL;
    void *login_data = NULL;
    ULONG clock_value = 3000;
    OwnedHttpEvents events;
    HTTP_API_Handle_t *replacement =
        reinterpret_cast<HTTP_API_Handle_t *>(uintptr_t{42});
    bool old_session_destroyed = false;
    const int requests = lose_first_post ? 2 : 1;
    EXPECT_CALL(GetCoreMock(), APISendSelfEvent(
        AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, _, _))
        .Times(requests)
        .WillOnce(Invoke([&](ULONG event, void *payload, int length) {
            return lose_first_post ?
                ERROR : events.Copy(event, payload, length);
        }))
        .WillRepeatedly(Invoke(&events, &OwnedHttpEvents::Copy));

    PrepareRealTimerWheel(GetCoreMock(), GetLpsMock(), clock_value);
    ASSERT_TRUE(APPBASE_IsSystemTimeAvailable());
    APPBASE_HandlePassiveStandby(SHUTDOWN_MODE);

    EXPECT_CALL(GetCoreMock(), APIGetUtcNdsCurrentTime(_))
        .Times(lose_first_post ? 4 : 2)
        .WillRepeatedly(Invoke([](NDS_TIME *time) {
            std::memset(time, 0, sizeof(*time));
            return OK;
        }));
    EXPECT_CALL(GetCoreMock(), APINdsTimeToAnsiTimeType(_, _))
        .Times(lose_first_post ? 4 : 2)
        .WillRepeatedly(Invoke(
            [&clock_value](const NDS_TIME *, ULONG *time) {
                *time = ++clock_value;
                return OK;
            }));
    EXPECT_CALL(GetLpsMock(), LPS_API_SecondHandler())
        .Times(lose_first_post ? 2 : 1)
        .WillRepeatedly(Return(OK));
    EXPECT_CALL(GetCoreMock(), APIMalloc(_)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFree(_)).Times(0);

    ExpectSubscriberManagementConfigLoad(GetConfigMock());
    InitializeSubscriberManagementHttpClient(GetHttpMock());
    ExpectLoginFormHeader(GetHttpMock());

    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(requests)
        .WillOnce(Return(login))
        .WillRepeatedly(Return(replacement));
    EXPECT_CALL(GetHttpMock(), HTTP_API_Setopt(_, _))
        .Times(17 * requests)
        .WillRepeatedly(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(), HTTP_API_ASYNC_Perform(queue, _, _, _))
        .Times(requests)
        .WillRepeatedly(Invoke(
            [&](HTTP_API_ASYNC_Handle_t *, HTTP_API_Handle_t *session,
                HTTP_API_ASYNC_NotificationCB_t callback, void *data) {
                login_callback = callback;
                login_data = data;
                if (session == replacement)
                {
                    EXPECT_EQ(old_session_destroyed, true);
                }
                EXPECT_EQ(GetHttpMock().WriteResponseBody(session, response),
                          std::strlen(response));
                return HTTP_API_E_OK;
            }));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_GetInfo(lose_first_post ? replacement : login,
                         HTTP_API_INFO_RESPONSE_CODE))
        .Times(1)
        .WillOnce(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(login))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *) {
            old_session_destroyed = true;
        }));
    if (lose_first_post)
    {
        EXPECT_CALL(GetHttpMock(),
            HTTP_API_GetInfo(login, HTTP_API_INFO_RESPONSE_CODE)).Times(0);
        EXPECT_CALL(GetHttpMock(),
            HTTP_API_ASYNC_CancelDownload(queue, login))
            .Times(1)
            .WillOnce(Return(HTTP_API_E_INTERNAL_ERROR));
        EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(replacement))
            .Times(1);
    }
    /* A terminal authentication failure must never reach the second step. */
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_SlistAppend(NULL, StrEq("Accept:application/json")))
        .Times(0);

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListener);
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(login_callback, nullptr);

    GetHttpMock().SetResponseCode(login, 200);
    login_callback(login, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                   HTTP_API_E_OK, login_data);
    EXPECT_EQ(old_session_destroyed, false);

    if (lose_first_post)
    {
        EXPECT_EQ(events.Size(), size_t{0});
        EXPECT_EQ(g_renewal_listener_count, 0U);
        /* Completed transport cannot be canceled: consume the lost response
         * and release the old session before the real start timer runs. */
        EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
        EXPECT_EQ(old_session_destroyed, true);
        TIMEUTIL_SecondHandler(0, NULL);
        GetHttpMock().SetResponseCode(replacement, 200);
        login_callback(replacement, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                       HTTP_API_E_OK, login_data);
    }
    EXPECT_EQ(events.Size(), size_t{1});
    EXPECT_EQ(g_renewal_listener_count, 0U);
    events.Dispatch(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    EXPECT_EQ(g_renewal_listener_called, false);
    TIMEUTIL_SecondHandler(0, NULL);
    EXPECT_EQ(g_renewal_listener_called, true);
    EXPECT_EQ(g_renewal_listener_count, 1U);
    EXPECT_EQ(g_renewal_failure_reason, RENEWAL_FAILURE_REASON_OTHERS);
    EXPECT_EQ(g_renewal_status, SBS_STATUS_FAILED);
    EXPECT_EQ(std::strcmp(g_renewal_error_code, expected_code), 0);
    EXPECT_EQ(g_activation_code[0], '\0');

    ENGAPISubscrMgmtRegisterRenewalCodeListener(NULL);
    APPBASE_HandlePassiveStandby(SHUTDOWN_MODE);
}

/*
 * Test Case 1:
 * RequestRenewal_NoListenerDoesNotLoadConfigTestNegative
 *
 * The renewal API rejects the call before configuration or HTTP work when no
 * listener has been registered.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_NoListenerDoesNotLoadConfigTestNegative)
{
    ENGAPISubscrMgmtRegisterRenewalCodeListener(NULL);

    EXPECT_CALL(GetConfigMock(), SYSTEMCONFIG_OpenFile(_, _)).Times(0);
    EXPECT_CALL(GetHttpMock(), HTTP_API_ASYNC_Perform(_, _, _, _)).Times(0);

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), ERROR);
    EXPECT_EQ(g_renewal_listener_called, false);
}

/*
 * Test Case 2:
 * RequestRenewal_ConfigUnavailableReturnsErrorTestNegative
 *
 * With a listener registered, a failed configuration open is propagated and
 * does not initiate an HTTP request or notify the listener.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_ConfigUnavailableReturnsErrorTestNegative)
{
    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListener);

    EXPECT_CALL(GetConfigMock(),
        SYSTEMCONFIG_OpenFile(StrEq("subscrmgmt.cfg"), _))
        .Times(1)
        .WillOnce(Return(SYSTEMCONFIG_STATUS_OPEN_FAILED));
    EXPECT_CALL(GetHttpMock(), HTTP_API_ASYNC_Perform(_, _, _, _)).Times(0);

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), ERROR);
    EXPECT_EQ(g_renewal_listener_called, false);
}

/*
 * Test Case 3:
 * ReportNetworkStatus_ConfigUnavailableReturnsErrorTestNegative
 *
 * Network reporting follows the same shared configuration gate and returns
 * ERROR without starting transport work when configuration is unavailable.
 */
TEST_F(AppEngineSubscriberManagementTest,
    ReportNetworkStatus_ConfigUnavailableReturnsErrorTestNegative)
{
    EXPECT_CALL(GetConfigMock(),
        SYSTEMCONFIG_OpenFile(StrEq("subscrmgmt.cfg"), _))
        .Times(1)
        .WillOnce(Return(SYSTEMCONFIG_STATUS_OPEN_FAILED));
    EXPECT_CALL(GetHttpMock(), HTTP_API_ASYNC_Perform(_, _, _, _)).Times(0);

    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), ERROR);
}

/*
 * Test Case 4:
 * RequestRenewal_MissingLoginPasswordDoesNotDispatchTestNegative
 *
 * The real configuration parser requires credentials before building the
 * form-encoded LoginAuthority request or starting the HTTP transport.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_MissingLoginPasswordDoesNotDispatchTestNegative)
{
    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListener);
    EXPECT_CALL(GetConfigMock(),
        SYSTEMCONFIG_OpenFile(StrEq("subscrmgmt.cfg"), _))
        .Times(1)
        .WillOnce(Return(SYSTEMCONFIG_STATUS_OK));
    EXPECT_CALL(GetConfigMock(),
        SYSTEMCONFIG_GetStringValue(_, _, _, _, _))
        .Times(4)
        .WillRepeatedly(Invoke(
            [](SYSTEMCONFIG_HANDLE handle, const char *section,
               const char *key, uint32_t *length, char *buffer) {
                if (std::strcmp(key, "login_authority_password") == 0)
                {
                    return SYSTEMCONFIG_STATUS_KEYWORD_INVALID;
                }
                return ReadValidConfigString(
                    handle, section, key, length, buffer);
            }));
    EXPECT_CALL(GetConfigMock(), SYSTEMCONFIG_GetIntegerValue(_, _, _, _))
        .Times(0);
    EXPECT_CALL(GetConfigMock(), SYSTEMCONFIG_CloseFile(_))
        .Times(1)
        .WillOnce(Return(SYSTEMCONFIG_STATUS_OK));
    EXPECT_CALL(GetHttpMock(), HTTP_API_ASYNC_Perform(_, _, _, _))
        .Times(0);

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), ERROR);
    EXPECT_EQ(g_renewal_listener_called, false);
}

/*
 * Test Case 5:
 * GetReportNetworkStatusResult_InitialSnapshotTestPositive
 *
 * The diagnostics getter copies the in-memory initial result for consumers.
 */
TEST_F(AppEngineSubscriberManagementTest,
    GetReportNetworkStatusResult_InitialSnapshotTestPositive)
{
    REPORT_NETWORK_STATUS_RESULT result = {};

    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);

    EXPECT_EQ(result.timestamp, static_cast<ULONG>(0));
    EXPECT_EQ(result.status, SBS_STATUS_INVALID);
    EXPECT_EQ(result.error_code[0], static_cast<UBYTE>(0));
}

/*
 * Test Case 6:
 * SubscriptionAndNetworkRequests_UseRealComponentAndRecordFailureTestNegative
 *
 * Both APIs load the same configuration and dispatch through the real AppEngine
 * HTTP client. Both transports fail synchronously; network status records
 * diagnostics while the captured renewal POST body retains encoded credentials.
 */
TEST_F(AppEngineSubscriberManagementTest,
    SubscriptionAndNetworkRequests_UseRealComponentAndRecordFailureTestNegative)
{
    HTTP_API_ASYNC_Handle_t *queue =
        reinterpret_cast<HTTP_API_ASYNC_Handle_t *>(
            static_cast<uintptr_t>(1));
    HTTP_API_Handle_t *renewal_session =
        reinterpret_cast<HTTP_API_Handle_t *>(
            static_cast<uintptr_t>(2));
    HTTP_API_Handle_t *report_session =
        reinterpret_cast<HTTP_API_Handle_t *>(
            static_cast<uintptr_t>(3));
    REPORT_NETWORK_STATUS_RESULT result = {};
    bool form_body_matches = false;

    ExpectSubscriberManagementConfigLoad(GetConfigMock());
    InitializeSubscriberManagementHttpClient(GetHttpMock());
    ExpectLoginFormHeader(GetHttpMock());

    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(2)
        .WillOnce(Return(renewal_session))
        .WillOnce(Return(report_session));
    EXPECT_CALL(GetHttpMock(), HTTP_API_Setopt(_, _))
        .Times(34)
        .WillRepeatedly(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_ASYNC_Perform(queue, renewal_session, _, _))
        .Times(1)
        .WillOnce(Invoke(
            [&](HTTP_API_ASYNC_Handle_t *, HTTP_API_Handle_t *session,
                HTTP_API_ASYNC_NotificationCB_t, void *) {
                /* Compare while the session exists. Never print the body:
                 * a failed string assertion would reveal credentials. */
                form_body_matches =
                    std::strcmp(GetHttpMock().PostBody(session).c_str(),
                        "grant_type=password&username=user+name%2B%26"
                        "&password=p%40ss%3Dword") == 0;
                return HTTP_API_E_INTERNAL_ERROR;
            }));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_ASYNC_Perform(queue, report_session, _, _))
        .Times(1)
        .WillOnce(Return(HTTP_API_E_INTERNAL_ERROR));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(renewal_session))
        .Times(1);
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(report_session))
        .Times(1);
    EXPECT_CALL(GetCoreMock(), APIGetLocalNdsCurrentTime(_))
        .Times(1)
        .WillOnce(Invoke([](NDS_TIME *time) {
            std::memset(time, 0, sizeof(*time));
            return OK;
        }));
    EXPECT_CALL(GetCoreMock(), APINdsTimeToAnsiTimeType(_, _))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<1>(static_cast<ULONG>(9001)),
                             Return(OK)));

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListener);
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), ERROR);
    EXPECT_EQ(form_body_matches, true);
    EXPECT_EQ(g_renewal_listener_called, false);

    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), ERROR);
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);

    EXPECT_EQ(result.status, SBS_STATUS_FAILED);
    EXPECT_EQ(result.timestamp, static_cast<ULONG>(9001));
    EXPECT_EQ(std::strcmp(reinterpret_cast<const char *>(result.error_code),
                          "ERR-LOCAL-ERROR"), 0);
}

/*
 * Test Case 7:
 * GetReportNetworkStatusResult_NullOutputDoesNotCrashTestNegative
 *
 * The result accessor safely ignores a NULL output pointer and leaves the
 * stored diagnostics snapshot untouched.
 */
TEST_F(AppEngineSubscriberManagementTest,
    GetReportNetworkStatusResult_NullOutputDoesNotCrashTestNegative)
{
    REPORT_NETWORK_STATUS_RESULT before = {};
    REPORT_NETWORK_STATUS_RESULT after = {};

    ENGAPISubscrMgmtGetReportNetworkStatusResult(&before);
    ENGAPISubscrMgmtGetReportNetworkStatusResult(NULL);
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&after);

    EXPECT_EQ(after.timestamp, before.timestamp);
    EXPECT_EQ(after.status, before.status);
    EXPECT_EQ(std::strcmp(
        reinterpret_cast<const char *>(after.error_code),
        reinterpret_cast<const char *>(before.error_code)), 0);
}

/*
 * Test Case 8:
 * RequestRenewal_ActivationSuccessNotifiesAfterTimerTestPositive
 *
 * Real login, timer, card identity and post-auth request code are exercised;
 * the listener is notified only after the response callback leaves HTTP.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_ActivationSuccessNotifiesAfterTimerTestPositive)
{
    CheckActivationResponse(
        "{\"isSuccess\":true,\"code\":\"12345678\","
        "\"iat\":100,\"exp\":200,\"error\":null}",
        SBS_STATUS_SUCCESS, "");
    EXPECT_EQ(std::strcmp(g_activation_code, "12345678"), 0);
    EXPECT_EQ(g_activation_issued_at, static_cast<ULONG>(100));
    EXPECT_EQ(g_activation_expires_at, static_cast<ULONG>(200));
}

/*
 * Test Case 9:
 * RequestRenewal_ActivationBusinessErrorNotifiesAfterTimerTestNegative
 *
 * A business failure uses the nested error.code, not the empty top-level code.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_ActivationBusinessErrorNotifiesAfterTimerTestNegative)
{
    CheckActivationResponse(
        "{\"isSuccess\":false,\"code\":\"\","
        "\"error\":{\"code\":\"ERR-30\",\"description\":{}}}",
        SBS_STATUS_FAILED, "ERR-30");
}

/*
 * Test Case 10:
 * RequestRenewal_ActivationMissingSuccessNotifiesErrorTestNegative
 *
 * A malformed HTTP 200 payload cannot be interpreted as a successful code.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_ActivationMissingSuccessNotifiesErrorTestNegative)
{
    CheckActivationResponse("{\"code\":\"12345678\"}",
                            SBS_STATUS_FAILED, "ERR-INVALID-RESPONSE");
}

/*
 * Test Case 11:
 * RequestRenewal_ActivationMissingCodeNotifiesErrorTestNegative
 *
 * isSuccess=true is insufficient without a non-empty activation code.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_ActivationMissingCodeNotifiesErrorTestNegative)
{
    CheckActivationResponse("{\"isSuccess\":true,\"code\":\"\"}",
                            SBS_STATUS_FAILED, "ERR-MISSING-CODE");
}

/*
 * Test Case 12:
 * RequestRenewal_ActivationErrorDescriptionsReachListenerTestNegative
 *
 * A business failure carrying localized descriptions is parsed into the
 * allocated description array and delivered to the listener, which owns the
 * data only for the duration of the callback.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_ActivationErrorDescriptionsReachListenerTestNegative)
{
    CheckActivationResponse(
        "{\"isSuccess\":false,\"code\":\"\","
        "\"error\":{\"code\":\"ERR-31\",\"description\":"
        "{\"eng\":\"Not allowed\",\"ara\":\"ghayr masmuh\"}}}",
        SBS_STATUS_FAILED, "ERR-31");

    EXPECT_EQ(g_renewal_description_count, static_cast<ULONG>(2));
    EXPECT_EQ(std::strcmp(g_renewal_first_description_language, "eng"), 0);
    EXPECT_EQ(std::strcmp(g_renewal_first_description_text, "Not allowed"), 0);
}

/*
 * Test Case 13:
 * RequestRenewal_LoginBusinessErrorNotifiesAfterTimerTestNegative
 *
 * HTTP 200 carrying a flat "error" field is a terminal authentication
 * failure: the server error code is reported and no activation request
 * is attempted.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_LoginBusinessErrorNotifiesAfterTimerTestNegative)
{
    CheckLoginAuthorityFailure("{\"error\":\"ERR-AUTH-01\"}", "ERR-AUTH-01");
}

/*
 * Test Case 14:
 * RequestRenewal_LoginMissingAccessTokenNotifiesErrorTestNegative
 *
 * HTTP 200 without an access_token cannot authorize the activation step, so
 * the flow terminates with the local access-token error code.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_LoginMissingAccessTokenNotifiesErrorTestNegative)
{
    CheckLoginAuthorityFailure("{\"token_type\":\"bearer\",\"expires_in\":3599}",
                               "ERR-ACCESS-TOKEN");
}

/*
 * Test Case 15:
 * RequestRenewal_CancelInFlightRequestAndIgnoreStaleCallbackTestPositive
 *
 * A replacement renewal request cancels the active transport request. The
 * canceled request's late callback is stale and must not affect the replacement
 * request or notify the listener.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_CancelInFlightRequestAndIgnoreStaleCallbackTestPositive)
{
    OwnedHttpEvents events;
    EXPECT_CALL(GetCoreMock(), APISendSelfEvent(
        AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, _, _))
        .Times(1)
        .WillOnce(Invoke(&events, &OwnedHttpEvents::Copy));
    HTTP_API_ASYNC_Handle_t *queue =
        reinterpret_cast<HTTP_API_ASYNC_Handle_t *>(
            static_cast<uintptr_t>(1));
    HTTP_API_Handle_t *active_session =
        reinterpret_cast<HTTP_API_Handle_t *>(
            static_cast<uintptr_t>(3));
    HTTP_API_ASYNC_NotificationCB_t active_callback = NULL;
    void *active_user_data = NULL;

    ExpectSubscriberManagementConfigLoad(GetConfigMock());
    InitializeSubscriberManagementHttpClient(GetHttpMock());
    ExpectLoginFormHeader(GetHttpMock());

    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(1)
        .WillOnce(Return(active_session));
    EXPECT_CALL(GetHttpMock(), HTTP_API_Setopt(_, _))
        .Times(17)
        .WillRepeatedly(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_ASYNC_Perform(queue, active_session, _, _))
        .Times(1)
        .WillOnce(DoAll(
            testing::SaveArg<2>(&active_callback),
            testing::SaveArg<3>(&active_user_data),
            Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_ASYNC_CancelDownload(queue, active_session))
        .Times(2)
        .WillOnce(Return(HTTP_API_E_INTERNAL_ERROR))
        .WillOnce(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(active_session))
        .Times(1);

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListener);

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(active_callback, nullptr);

    /* A rejected cancellation leaves the old request active. */
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), ERROR);

    /* A successful retry defers replacement until the old callback. */
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);

    EXPECT_EQ(g_renewal_listener_called, false);
    active_callback(active_session,
                    HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED,
                    SYSTEM_STATUS_NOT_OK,
                    active_user_data);
    events.Dispatch(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);

    EXPECT_EQ(g_renewal_listener_called, false);
    ENGAPISubscrMgmtRegisterRenewalCodeListener(NULL);
}

/*
 * Test Case 16:
 * RequestRenewal_FailedAuthCallbackDoesNotStartConcurrentRequestTestPositive
 *
 * A transport failure in the authentication callback schedules a retry. A new
 * API request while the deferred retry is pending does not start a concurrent
 * transport request.
 */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_FailedAuthCallbackDoesNotStartConcurrentRequestTestPositive)
{
    OwnedHttpEvents events;
    ULONG clock_value = 4000;
    EXPECT_CALL(GetCoreMock(), APISendSelfEvent(
        AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, _, _))
        .Times(1)
        .WillOnce(Invoke(&events, &OwnedHttpEvents::Copy));
    PrepareRealTimerWheel(GetCoreMock(), GetLpsMock(), clock_value);
    HTTP_API_ASYNC_Handle_t *queue =
        reinterpret_cast<HTTP_API_ASYNC_Handle_t *>(
            static_cast<uintptr_t>(1));
    HTTP_API_Handle_t *failed_session =
        reinterpret_cast<HTTP_API_Handle_t *>(
            static_cast<uintptr_t>(5));
    HTTP_API_ASYNC_NotificationCB_t auth_callback = NULL;
    void *auth_user_data = NULL;

    ExpectSubscriberManagementConfigLoad(GetConfigMock());
    InitializeSubscriberManagementHttpClient(GetHttpMock());
    ExpectLoginFormHeader(GetHttpMock());

    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(1)
        .WillOnce(Return(failed_session));
    EXPECT_CALL(GetHttpMock(), HTTP_API_Setopt(_, _))
        .Times(17)
        .WillRepeatedly(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_ASYNC_Perform(queue, failed_session, _, _))
        .Times(1)
        .WillOnce(DoAll(
            testing::SaveArg<2>(&auth_callback),
            testing::SaveArg<3>(&auth_user_data),
            Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(failed_session))
        .Times(1);

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListener);

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(auth_callback, nullptr);
    auth_callback(failed_session,
                  HTTP_API_ASYNC_EVENT_ERROR,
                  SYSTEM_STATUS_NOT_OK,
                  auth_user_data);
    events.Dispatch(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);

    /* Completion of the transport clears its handle; a retry is deferred. */
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);

    EXPECT_EQ(g_renewal_listener_called, false);
    ENGAPISubscrMgmtRegisterRenewalCodeListener(NULL);

    /* Finish the deferred retry with a failed session creation so its active
     * request state and notification timer do not leak into later tests. */
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(1)
        .WillOnce(Return(nullptr));
    TIMEUTIL_SecondHandler(0, NULL);
    TIMEUTIL_SecondHandler(0, NULL);
    EXPECT_EQ(g_renewal_listener_called, false);
}

/*
 * Test Case 17:
 * ReportNetworkStatus_AuthThenInvalidCardRecordsFailureTestNegative
 *
 * The HTTP test adapter feeds a login-authority response through the real
 * write callback. The real auth callback schedules the report timer; a timer
 * tick attempts the report, but the real Videoguard component has no ready
 * smart card, so no second HTTP request is sent and diagnostics record failure.
 */
TEST_F(AppEngineSubscriberManagementTest,
    ReportNetworkStatus_AuthThenInvalidCardRecordsFailureTestNegative)
{
    OwnedHttpEvents events;
    EXPECT_CALL(GetCoreMock(), APISendSelfEvent(
        AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE, _, _))
        .Times(1)
        .WillOnce(Invoke(&events, &OwnedHttpEvents::Copy));
    HTTP_API_ASYNC_Handle_t *queue =
        reinterpret_cast<HTTP_API_ASYNC_Handle_t *>(
            static_cast<uintptr_t>(1));
    HTTP_API_Handle_t *login_session =
        reinterpret_cast<HTTP_API_Handle_t *>(
            static_cast<uintptr_t>(7));
    const char *login_response = "{\"access_token\":\"l2-test-token\"}";
    HTTP_API_ASYNC_NotificationCB_t login_callback = NULL;
    void *login_user_data = NULL;
    REPORT_NETWORK_STATUS_RESULT result = {};
    ULONG clock_value = 1000;

    /* Reset the real timer wheel, then give its Core time source a predictable
     * advancing clock so the zero-delay deferred step is dispatched once. */
    ON_CALL(GetCoreMock(), APIGetUtcNdsCurrentTime(_))
        .WillByDefault(Invoke([](NDS_TIME *nds_time) {
            std::memset(nds_time, 0, sizeof(*nds_time));
            return OK;
        }));
    ON_CALL(GetCoreMock(), APINdsTimeToAnsiTimeType(_, _))
        .WillByDefault(Invoke(
            [&clock_value](const NDS_TIME *nds_time, ULONG *ansi_time) {
                (void)nds_time;
                *ansi_time = ++clock_value;
                return OK;
            }));
    ON_CALL(GetCoreMock(), APIClearTimerCallback(_))
        .WillByDefault(Return(OK));
    ON_CALL(GetCoreMock(), APIFree(_))
        .WillByDefault(Invoke([](void *memory) {
            std::free(memory);
        }));
    ASSERT_TRUE(APPBASE_IsSystemTimeAvailable());
    APPBASE_HandlePassiveStandby(SHUTDOWN_MODE);

    EXPECT_CALL(GetCoreMock(), APIGetUtcNdsCurrentTime(_))
        .Times(4)
        .WillRepeatedly(Invoke([](NDS_TIME *nds_time) {
            std::memset(nds_time, 0, sizeof(*nds_time));
            return OK;
        }));
    EXPECT_CALL(GetCoreMock(), APIGetLocalNdsCurrentTime(_))
        .Times(2)
        .WillRepeatedly(Invoke([](NDS_TIME *time) {
            std::memset(time, 0, sizeof(*time));
            return OK;
        }));
    EXPECT_CALL(GetCoreMock(), APINdsTimeToAnsiTimeType(_, _))
        .Times(6)
        .WillOnce(Invoke(
            [&clock_value](const NDS_TIME *nds_time, ULONG *ansi_time) {
                (void)nds_time;
                *ansi_time = ++clock_value;
                return OK;
            }))
        .WillOnce(Invoke(
            [&clock_value](const NDS_TIME *nds_time, ULONG *ansi_time) {
                (void)nds_time;
                *ansi_time = ++clock_value;
                return OK;
            }))
        .WillRepeatedly(DoAll(
            SetArgPointee<1>(static_cast<ULONG>(9002)), Return(OK)));
    EXPECT_CALL(GetLpsMock(), LPS_API_SecondHandler())
        .Times(1)
        .WillOnce(Return(OK));

    ExpectSubscriberManagementConfigLoad(GetConfigMock());
    InitializeSubscriberManagementHttpClient(GetHttpMock());
    ExpectLoginFormHeader(GetHttpMock());

    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(1)
        .WillOnce(Return(login_session));
    EXPECT_CALL(GetHttpMock(), HTTP_API_Setopt(_, _))
        .Times(17)
        .WillRepeatedly(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_ASYNC_Perform(queue, login_session, _, _))
        .Times(1)
        .WillOnce(Invoke(
            [&](HTTP_API_ASYNC_Handle_t *,
                HTTP_API_Handle_t *session,
                HTTP_API_ASYNC_NotificationCB_t callback,
                void *user_data) {
                login_callback = callback;
                login_user_data = user_data;
                EXPECT_EQ(GetHttpMock().WriteResponseBody(
                    session, login_response), std::strlen(login_response));
                return HTTP_API_E_OK;
            }));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_GetInfo(login_session, HTTP_API_INFO_RESPONSE_CODE))
        .Times(1)
        .WillOnce(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(login_session))
        .Times(1);

    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), OK);
    ASSERT_NE(login_callback, nullptr);

    GetHttpMock().SetResponseCode(login_session, 200);
    login_callback(login_session,
                   HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                   HTTP_API_E_OK,
                   login_user_data);
    events.Dispatch(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE);

    /* The auth callback has only scheduled the second request at this point. */
    TIMEUTIL_SecondHandler(0, NULL);

    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);
    EXPECT_EQ(result.status, SBS_STATUS_FAILED);
    EXPECT_EQ(result.timestamp, static_cast<ULONG>(9002));

    APPBASE_HandlePassiveStandby(SHUTDOWN_MODE);
}

/*
 * Test Case 18:
 * ReportNetworkStatus_ReadyCardCompletesReportCallbackTestPositive
 *
 * The real Videoguard card identity flows through the deferred report POST.
 * HTTP 200 in the report callback publishes success without a UI listener.
 */
TEST_F(AppEngineSubscriberManagementTest,
    ReportNetworkStatus_ReadyCardCompletesReportCallbackTestPositive)
{
    CheckNetworkResponse(false);
}

void AppEngineSubscriberManagementTest::CheckNetworkResponse(
    bool lose_report_post)
{
    HTTP_API_ASYNC_Handle_t *queue =
        reinterpret_cast<HTTP_API_ASYNC_Handle_t *>(uintptr_t{1});
    HTTP_API_Handle_t *login =
        reinterpret_cast<HTTP_API_Handle_t *>(uintptr_t{31});
    HTTP_API_Handle_t *report =
        reinterpret_cast<HTTP_API_Handle_t *>(uintptr_t{32});
    HTTP_API_Slist_t *headers =
        reinterpret_cast<HTTP_API_Slist_t *>(uintptr_t{33});
    HTTP_API_ASYNC_NotificationCB_t login_callback = NULL;
    HTTP_API_ASYNC_NotificationCB_t report_callback = NULL;
    void *login_data = NULL;
    void *report_data = NULL;
    PL_CA_CARD_CONFIG_EX card_config = {};
    REPORT_NETWORK_STATUS_RESULT result = {};
    REPORT_NETWORK_STATUS_RESULT previous_result = {};
    ULONG clock_value = 2000;
    const char *token = "{\"access_token\":\"l2-token\"}";
    bool card_body_matches = false;
    unsigned inspected_sessions = 0;
    unsigned destroyed_sessions = 0;
    OwnedHttpEvents events;
    EXPECT_CALL(GetCoreMock(), APISendSelfEvent(
        AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE, _, _))
        .Times(2)
        .WillOnce(Invoke(&events, &OwnedHttpEvents::Copy))
        .WillOnce(Invoke([&](ULONG event, void *payload, int length) {
            return lose_report_post ?
                ERROR : events.Copy(event, payload, length);
        }));

    EXPECT_EQ(VIDEOGUARD_HandlePassiveStandby(STANDBY_MODE), OK);
    card_config.tag = CA_CARD_CONFIG_TYPE_1;
    card_config.card_config.card_config_type1.card_id = 123456;
    EXPECT_EQ(VIDEOGUARD_PropagateEvent(
                  EV_CA_CARD_CONFIG_EX, &card_config), OK);

    ON_CALL(GetCoreMock(), APIGetUtcNdsCurrentTime(_))
        .WillByDefault(Invoke([](NDS_TIME *time) {
            std::memset(time, 0, sizeof(*time));
            return OK;
        }));
    ON_CALL(GetCoreMock(), APINdsTimeToAnsiTimeType(_, _))
        .WillByDefault(Invoke(
            [&clock_value](const NDS_TIME *, ULONG *time) {
                *time = ++clock_value;
                return OK;
            }));
    ON_CALL(GetCoreMock(), APIClearTimerCallback(_))
        .WillByDefault(Return(OK));
    ON_CALL(GetCoreMock(), APIFree(_))
        .WillByDefault(Invoke([](void *memory) { std::free(memory); }));
    ASSERT_TRUE(APPBASE_IsSystemTimeAvailable());
    APPBASE_HandlePassiveStandby(SHUTDOWN_MODE);
    EXPECT_CALL(GetCoreMock(), APIGetUtcNdsCurrentTime(_))
        .Times(lose_report_post ? 7 : 4)
        .WillRepeatedly(Invoke([](NDS_TIME *time) {
            std::memset(time, 0, sizeof(*time));
            return OK;
        }));
    EXPECT_CALL(GetCoreMock(), APIGetLocalNdsCurrentTime(_))
        .Times(1)
        .WillOnce(Invoke([](NDS_TIME *time) {
            std::memset(time, 0, sizeof(*time));
            time->mjd = 1;
            return OK;
        }));
    EXPECT_CALL(GetCoreMock(), APINdsTimeToAnsiTimeType(_, _))
        .Times(lose_report_post ? 8 : 5)
        .WillRepeatedly(Invoke(
            [&clock_value](const NDS_TIME *nds, ULONG *time) {
                *time = nds->mjd == 1 ? 9003 : ++clock_value;
                return OK;
            }));
    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(1)
        .WillOnce(Invoke([](size_t size) { return std::malloc(size); }));
    EXPECT_CALL(GetCoreMock(), APIFree(_))
        .Times(1)
        .WillOnce(Invoke([](void *memory) { std::free(memory); }));
    EXPECT_CALL(GetLpsMock(), LPS_API_SecondHandler())
        .Times(lose_report_post ? 3 : 1)
        .WillRepeatedly(Return(OK));

    ExpectSubscriberManagementConfigLoad(GetConfigMock());
    InitializeSubscriberManagementHttpClient(GetHttpMock());
    ExpectLoginFormHeader(GetHttpMock());
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(2)
        .WillOnce(Return(login))
        .WillOnce(Return(report));
    EXPECT_CALL(GetHttpMock(), HTTP_API_Setopt(_, _))
        .Times(34)
        .WillRepeatedly(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_SlistAppend(NULL, StrEq("Accept:application/json")))
        .Times(1)
        .WillOnce(Return(headers));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SlistAppend(headers, _))
        .Times(2)
        .WillRepeatedly(Return(headers));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SlistFreeAll(headers))
        .Times(1);
    EXPECT_CALL(GetHttpMock(), HTTP_API_ASYNC_Perform(queue, login, _, _))
        .Times(1)
        .WillOnce(Invoke(
            [&](HTTP_API_ASYNC_Handle_t *, HTTP_API_Handle_t *session,
                HTTP_API_ASYNC_NotificationCB_t callback, void *data) {
                login_callback = callback;
                login_data = data;
                EXPECT_EQ(GetHttpMock().WriteResponseBody(session, token),
                          std::strlen(token));
                return HTTP_API_E_OK;
            }));
    EXPECT_CALL(GetHttpMock(), HTTP_API_ASYNC_Perform(queue, report, _, _))
        .Times(1)
        .WillOnce(Invoke(
            [&](HTTP_API_ASYNC_Handle_t *, HTTP_API_Handle_t *session,
                HTTP_API_ASYNC_NotificationCB_t callback, void *data) {
                report_callback = callback;
                report_data = data;
                card_body_matches =
                    std::strcmp(GetHttpMock().PostBody(session).c_str(),
                                "{\"ScNumber\":\"123456\"}") == 0;
                return HTTP_API_E_OK;
            }));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_GetInfo(login, HTTP_API_INFO_RESPONSE_CODE))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *, HTTP_API_Info_t) {
            ++inspected_sessions;
            return HTTP_API_E_OK;
        }));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_GetInfo(report, HTTP_API_INFO_RESPONSE_CODE))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *, HTTP_API_Info_t) {
            ++inspected_sessions;
            return HTTP_API_E_OK;
        }));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(login))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *) { ++destroyed_sessions; }));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(report))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *) { ++destroyed_sessions; }));

    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), OK);
    ASSERT_NE(login_callback, nullptr);
    GetHttpMock().SetResponseCode(login, 200);
    login_callback(login, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                   HTTP_API_E_OK, login_data);
    EXPECT_EQ(events.Size(), size_t{1});
    EXPECT_EQ(inspected_sessions, 0U);
    EXPECT_EQ(destroyed_sessions, 0U);
    EXPECT_EQ(report_callback, nullptr);
    events.Dispatch(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE);
    EXPECT_EQ(inspected_sessions, 1U);
    EXPECT_EQ(destroyed_sessions, 1U);
    EXPECT_EQ(report_callback, nullptr);
    TIMEUTIL_SecondHandler(0, NULL);
    ASSERT_NE(report_callback, nullptr);
    EXPECT_EQ(card_body_matches, true);
    GetHttpMock().SetResponseCode(report, 200);
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&previous_result);
    report_callback(report, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                    HTTP_API_E_OK, report_data);
    EXPECT_EQ(inspected_sessions, 1U);
    EXPECT_EQ(destroyed_sessions, 1U);
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);
    EXPECT_EQ(result.status, previous_result.status);
    EXPECT_EQ(result.timestamp, previous_result.timestamp);
    EXPECT_STREQ(reinterpret_cast<const char *>(result.error_code),
                 reinterpret_cast<const char *>(previous_result.error_code));
    if (lose_report_post)
    {
        EXPECT_EQ(events.Size(), size_t{0});
        TIMEUTIL_SecondHandler(0, NULL);
    }
    else
    {
        EXPECT_EQ(events.Size(), size_t{1});
        events.Dispatch(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE);
    }

    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);
    EXPECT_EQ(result.status, SBS_STATUS_SUCCESS);
    EXPECT_EQ(inspected_sessions, 2U);
    EXPECT_EQ(destroyed_sessions, 2U);
    EXPECT_EQ(result.timestamp, static_cast<ULONG>(9003));
    EXPECT_EQ(inspected_sessions, 2U);
    EXPECT_EQ(destroyed_sessions, 2U);
    EXPECT_EQ(result.error_code[0], static_cast<UBYTE>(0));
    EXPECT_EQ(events.Size(), size_t{0});
    if (lose_report_post)
    {
        /* Exact GetInfo/destroy/free counts above reject a second replay. */
        TIMEUTIL_SecondHandler(0, NULL);
        ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);
        EXPECT_EQ(result.status, SBS_STATUS_SUCCESS);
        EXPECT_EQ(result.timestamp, static_cast<ULONG>(9003));
    }
    APPBASE_HandlePassiveStandby(SHUTDOWN_MODE);
    EXPECT_EQ(VIDEOGUARD_HandlePassiveStandby(SHUTDOWN_MODE), OK);
}

/*
 * Test Case 19:
 * ReportNetworkStatus_HttpUnauthorizedWaitsForRetryTimerTestPositive
 *
 * A completed HTTP transfer with a non-200 status is not a successful login.
 * The callback retains the request for a deferred retry; a second trigger
 * before the timer runs must not start another transport request.
 */
TEST_F(AppEngineSubscriberManagementTest,
    ReportNetworkStatus_HttpUnauthorizedWaitsForRetryTimerTestPositive)
{
    OwnedHttpEvents events;
    ULONG clock_value = 5000;
    EXPECT_CALL(GetCoreMock(), APISendSelfEvent(
        AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE, _, _))
        .Times(1)
        .WillOnce(Invoke(&events, &OwnedHttpEvents::Copy));
    PrepareRealTimerWheel(GetCoreMock(), GetLpsMock(), clock_value);
    HTTP_API_ASYNC_Handle_t *queue =
        reinterpret_cast<HTTP_API_ASYNC_Handle_t *>(
            static_cast<uintptr_t>(1));
    HTTP_API_Handle_t *session =
        reinterpret_cast<HTTP_API_Handle_t *>(
            static_cast<uintptr_t>(11));
    HTTP_API_ASYNC_NotificationCB_t callback = NULL;
    void *user_data = NULL;

    ExpectSubscriberManagementConfigLoad(GetConfigMock());
    InitializeSubscriberManagementHttpClient(GetHttpMock());
    ExpectLoginFormHeader(GetHttpMock());

    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(1)
        .WillOnce(Return(session));
    EXPECT_CALL(GetHttpMock(), HTTP_API_Setopt(_, _))
        .Times(17)
        .WillRepeatedly(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_ASYNC_Perform(queue, session, _, _))
        .Times(1)
        .WillOnce(DoAll(
            testing::SaveArg<2>(&callback),
            testing::SaveArg<3>(&user_data),
            Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetHttpMock(),
        HTTP_API_GetInfo(session, HTTP_API_INFO_RESPONSE_CODE))
        .Times(1)
        .WillOnce(Return(HTTP_API_E_OK));
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(session))
        .Times(1);

    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), OK);
    ASSERT_NE(callback, nullptr);
    GetHttpMock().SetResponseCode(session, 401);
    callback(session, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
             HTTP_API_E_OK, user_data);
    events.Dispatch(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE);

    /* The retry is queued, not dispatched from the HTTP worker. */
    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), OK);

    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionCreate())
        .Times(1)
        .WillOnce(Return(nullptr));
    TIMEUTIL_SecondHandler(0, NULL);
}

/*
 * Test Case 20: Both public handlers reject NULL before inspecting a payload.
 */
TEST_F(AppEngineSubscriberManagementTest,
    HandleRenewalHttpResponse_NullPayloadTestNegative)
{
    EXPECT_CALL(GetHttpMock(), HTTP_API_GetInfo(_, _)).Times(0);
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(_)).Times(0);
    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleRenewalHttpResponse(
        AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, NULL), ERROR);
    EXPECT_EQ(g_renewal_listener_count, 0U);
}

/* Test Case 21: Wrong event rejects even a non-NULL opaque payload. */
TEST_F(AppEngineSubscriberManagementTest,
    HandleRenewalHttpResponse_WrongEventTestNegative)
{
    std::max_align_t opaque = {};
    EXPECT_CALL(GetHttpMock(), HTTP_API_GetInfo(_, _)).Times(0);
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(_)).Times(0);
    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleRenewalHttpResponse(
        AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE, &opaque), ERROR);
    EXPECT_EQ(g_renewal_listener_count, 0U);
}

/* Test Case 22: Network handler NULL input performs no transport work. */
TEST_F(AppEngineSubscriberManagementTest,
    HandleNetworkHttpResponse_NullPayloadTestNegative)
{
    EXPECT_CALL(GetHttpMock(), HTTP_API_GetInfo(_, _)).Times(0);
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(_)).Times(0);
    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleNetworkHttpResponse(
        AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE, NULL), ERROR);
}

/* Test Case 23: Reject the renewal event before dereferencing its payload. */
TEST_F(AppEngineSubscriberManagementTest,
    HandleNetworkHttpResponse_WrongEventTestNegative)
{
    std::max_align_t opaque = {};
    EXPECT_CALL(GetHttpMock(), HTTP_API_GetInfo(_, _)).Times(0);
    EXPECT_CALL(GetHttpMock(), HTTP_API_SessionDestroy(_)).Times(0);
    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleNetworkHttpResponse(
        AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, &opaque), ERROR);
}

/* Test Case 24: Lost worker completion is consumed by the next renewal API. */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_FailedEventPostConsumedByNextRequestTestPositive)
{
    CheckLoginAuthorityFailure("{\"access_token\":\"\"}",
                              "ERR-ACCESS-TOKEN", true);
}

/* Test Case 25: Real poll timer replays a lost report completion once. */
TEST_F(AppEngineSubscriberManagementTest,
    ReportNetworkStatus_FailedEventPostReplayedOnceTestPositive)
{
    CheckNetworkResponse(true);
}

/* Test Case 26: Empty bearer token is terminal, not a retry or header value. */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_EmptyBearerTokenTestNegative)
{
    CheckLoginAuthorityFailure("{\"access_token\":\"\"}", "ERR-ACCESS-TOKEN");
}

/* Test Case 27: A whitespace-bearing token cannot reach the second step. */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_InvalidBearerTokenTestNegative)
{
    CheckLoginAuthorityFailure("{\"access_token\":\"bad token\"}",
                              "ERR-ACCESS-TOKEN");
}

/* Test Case 28: Capacity includes the terminator; all 127 bytes survive. */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_ActivationCode127BytesTestPositive)
{
    const std::string code(127, '7');
    const std::string response =
        "{\"isSuccess\":true,\"code\":\"" + code + "\"}";
    CheckActivationResponse(response.c_str(), SBS_STATUS_SUCCESS, "");
    EXPECT_EQ(std::strlen(g_activation_code), size_t{127});
    EXPECT_EQ(std::strcmp(g_activation_code, code.c_str()), 0);
    EXPECT_EQ(g_renewal_failure_reason, RENEWAL_FAILURE_REASON_NONE);
}

/* Test Case 29: A 128-byte code fails rather than notifying success. */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_ActivationCode128BytesTestNegative)
{
    const std::string response = "{\"isSuccess\":true,\"code\":\"" +
        std::string(128, '7') + "\"}";
    CheckActivationResponse(response.c_str(), SBS_STATUS_FAILED,
                            "ERR-MISSING-CODE");
    /* Failure does not contractually clear the decoder's partial code.
     * The helper verifies exactly one failed notification, never success. */
    EXPECT_EQ(g_renewal_failure_reason, RENEWAL_FAILURE_REASON_OTHERS);
}

/* Test Case 30: Real Arabic UTF-8 occupies 254 of the 256 description bytes. */
TEST_F(AppEngineSubscriberManagementTest,
    RequestRenewal_ArabicDescriptionNearCapacityTestNegative)
{
    std::string arabic;
    for (unsigned i = 0; i < 127; ++i)
    {
        arabic += u8"ع";
    }
    const std::string response =
        "{\"isSuccess\":false,\"error\":{\"code\":\"ERR-AR\","
        "\"description\":{\"ara\":\"" + arabic + "\"}}}";
    CheckActivationResponse(response.c_str(), SBS_STATUS_FAILED, "ERR-AR");
    EXPECT_EQ(g_renewal_description_count, static_cast<ULONG>(1));
    EXPECT_EQ(std::strcmp(g_renewal_first_description_language, "ara"), 0);
    EXPECT_EQ(std::strlen(g_renewal_first_description_text), size_t{254});
    EXPECT_EQ(std::strcmp(g_renewal_first_description_text, arabic.c_str()), 0);
    EXPECT_EQ(g_renewal_failure_reason,
              RENEWAL_FAILURE_REASON_NW_ILLIGITIMATE_USAGE);
}
