/******************************************************************************
 * Copyright (c) Synamedia Limited 2024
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

#include <memory>

// Aws
#include <aws/core/http/HttpClient.h>
#include <aws/core/http/HttpClientFactory.h>
#include <aws/core/http/HttpResponse.h>
#include <aws/core/http/URI.h>
#include <aws/core/utils/stream/ResponseStream.h>

#include "Context.h"

#define CONN_CHECK_API       "http://localhost:8081/middleware/test/connectionState"
#define CONN_STATE           "connectionState"
#define CONN_STATE_CONNECTED "connected"

class ConnectionState {
    bool m_connected;

public:
    ConnectionState(bool connected)
        : m_connected(connected)
    {
    }

    // app mode is connected / disconnected
    bool isConnected() const
    {
        return m_connected;
    }

    static std::shared_ptr<ConnectionState> fromJson(const Aws::Utils::Json::JsonView& json)
    {
        CL_LOG_ENTRY;
        /*
         * sample response
         * ===============
         * {
         *   "connectionState": "connected"
         * }
         *
         */

        CL_LOG_TRACE("{}", json.WriteReadable());

        if (!json.KeyExists(CONN_STATE)) {
            return nullptr;
        }

        CL_LOG_EXIT;
        return std::make_shared<ConnectionState>(json.GetString(CONN_STATE) == CONN_STATE_CONNECTED);
    }
};

using namespace Aws::Http;
using ConnStateCallback_t = std::function<void(const std::shared_ptr<ConnectionState>&)>;

class NetworkStatusFetcher {
    Context& ctx;
    std::string m_uri;
    ConnStateCallback_t m_cb;

public:
    NetworkStatusFetcher(Context& ctx)
        : ctx(ctx)
        , m_uri(CONN_CHECK_API)
    {
    }

    void fetchConnectionStateAsync(const ConnStateCallback_t& cb)
    {
        CL_LOG_ENTRY;
        m_cb = cb;
        asio::post(ctx.pool, std::bind(&NetworkStatusFetcher::fetchConnectionState, this));
        CL_LOG_EXIT;
    }

    std::shared_ptr<ConnectionState> fetchConnectionStateSync()
    {
        CL_LOG_ENTRY;
        auto req = CreateHttpRequest(URI(m_uri), HttpMethod::HTTP_GET, Aws::Utils::Stream::DefaultResponseStreamFactoryMethod);

        req->SetAccept("application/json; charset=utf-8");

        auto resp = ctx.httpClient->MakeRequest(req);

        if (resp->GetResponseCode() != HttpResponseCode::OK) {
            CL_LOG_ERROR("HTTP GET:\n\t {}\tStatusCode {}\tErrMsg: {}", m_uri,
                int(resp->GetResponseCode()),
                resp->GetClientErrorMessage());
            return nullptr;
        }

        const auto json = Aws::Utils::Json::JsonValue(resp->GetResponseBody());

        CL_LOG_EXIT;
        return ConnectionState::fromJson(json.View());
    }

private:
    // run in caller context
    void fetchConnectionState()
    {
        CL_LOG_ENTRY;
        auto connState = fetchConnectionStateSync();

        m_cb(connState);
        CL_LOG_EXIT;
    }
};
