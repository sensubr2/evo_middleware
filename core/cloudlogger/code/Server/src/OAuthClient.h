/******************************************************************************
 * Copyright (c) Synamedia Limited 2023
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
 *****************************************************************************/
#pragma once

#include <asio.hpp>
#include <chrono>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <system_error>

// Aws
#include <aws/core/http/HttpClient.h>
#include <aws/core/http/HttpClientFactory.h>
#include <aws/core/http/HttpResponse.h>
#include <aws/core/http/URI.h>
#include <aws/core/utils/json/JsonSerializer.h>
#include <aws/core/utils/stream/ResponseStream.h>

#include "Context.h"
#include "logger.h"

using AwsHttp         = std::shared_ptr<Aws::Http::HttpClient>;
using OAuthCallback_t = std::function<void(const std::string&)>;

class OAuthClient {
private:
    Context& ctx;
    asio::steady_timer m_retryTimer;
    std::string m_uri;

    OAuthCallback_t m_cb;

    static constexpr const int OAUTH_RETRY_INTERVAL = 10;
// #define TOKEN_EXCHANGE_URL "http://localhost:8081/oauth2/token"
#define KEY_ACCESS_TOKEN "access_token"
    static constexpr const char* const TOKEN_EXCHANGE_URL = "http://localhost:8081/oauth2/token";
    // static constexpr const char* const KEY_ACCESS_TOKEN = "access_token";
    static constexpr const char* const INVALID_OAUTH_TOKEN = "";

public:
    OAuthClient(Context& ctx)
        : ctx(ctx)
        , m_retryTimer(ctx.io)
        , m_uri(TOKEN_EXCHANGE_URL)
    {
    }

    inline void setUri(const std::string& uri) { m_uri = uri; }
    void setUri(const std::string&& uri) { m_uri = std::move(uri); }

    void fetchOAuthAsync(OAuthCallback_t cb)
    {
        m_cb = cb;
        asio::post(ctx.pool, std::bind(&OAuthClient::fetchOAuth, this));
    }

    std::string fetchOAuthSync()
    {
        CL_LOG_ENTRY;

        std::shared_ptr<::Aws::Http::HttpRequest> request(
            CreateHttpRequest(Aws::Http::URI(TOKEN_EXCHANGE_URL), Aws::Http::HttpMethod::HTTP_POST, Aws::Utils::Stream::DefaultResponseStreamFactoryMethod));

        request->AddQueryStringParameter("vwsFlags", "addOauthTokenInUri");
        request->AddQueryStringParameter("scope", "urn:synamedia:vcs:ovp:aws");
        request->AddQueryStringParameter("subject_token_type", "urn:ietf:params:oauth:token-type:access_token");
        request->AddQueryStringParameter("grant_type", "urn:ietf:params:oauth:grant-type:token-exchange");
        request->SetHeaderValue(Aws::Http::CONTENT_LENGTH_HEADER, "0");
        request->SetAccept("application/json; charset=utf-8");

        auto response = ctx.httpClient->MakeRequest(request);

        if (response->GetResponseCode() != Aws::Http::HttpResponseCode::OK) {
            std::stringstream ss;
            ss << "HTTP POST Failed:\n"
               << "\n\tURI: " << request->GetUri().GetURIString(true)
               << "\n\tStatusCode: " << int(response->GetResponseCode())
               << "\n\tErrMsg: " << response->GetClientErrorMessage();
            CL_LOG_ERROR("{}", ss.str());
            return INVALID_OAUTH_TOKEN;
        }

        auto responseJson = Aws::Utils::Json::JsonValue(response->GetResponseBody());

        if (!responseJson.WasParseSuccessful()) {
            CL_LOG_ERROR("Invalid token response. Err: {}", responseJson.GetErrorMessage());
            return INVALID_OAUTH_TOKEN;
        }

        auto json = responseJson.View();

        CL_LOG_INFO("Checking if response contains {}: {}", KEY_ACCESS_TOKEN, json.KeyExists(KEY_ACCESS_TOKEN));

        CL_LOG_ENTRY;
        return json.GetString(KEY_ACCESS_TOKEN);
    }

private:
    // run in caller context
    void fetchOAuth()
    {
        auto token = fetchOAuthSync();

        // empty token, implies invalid
        if (token.empty()) {
            // TODO: constexpr not working for integers
            // m_retryTimer.expires_after(std::chrono::seconds(this->OAUTH_RETRY_INTERVAL));
            m_retryTimer.expires_after(std::chrono::seconds(10));
            m_retryTimer.async_wait([this](const std::error_code& ec) {
                fetchOAuth();
            });
            return;
        }

        m_cb(token);
    }
};
