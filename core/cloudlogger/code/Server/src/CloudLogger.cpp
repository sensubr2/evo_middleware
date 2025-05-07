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
// standard includes
#include <memory>

// asio includes
#include <asio.hpp>

// aws includes
#include <aws/core/Aws.h>
#include <aws/core/client/ClientConfiguration.h>
#include <aws/core/client/DefaultRetryStrategy.h>
#include <aws/core/http/HttpClientFactory.h>
#include <aws/core/utils/memory/stl/AWSAllocator.h>

#include "CloudLogger.h"
#include "Command.h"
#include "CsdsClient.h"
#include "LogController.h"
#include "OAuthClient.h"
#include "logger.h"

constexpr uint32_t CsdsCL::MAX_LOG_ROTATION_WAIT_MS;
constexpr uint32_t CsdsCL::MIN_LOG_ROTATION_WAIT_MS;

// service main

static void startService(Aws::Client::ClientConfiguration& config)
{
    Context ctx(config);

    LogController logController { ctx };

    logController.run();
    ctx.io.run();
}

int CloudLogger_Init(void)
{
    std::cout << "CloudLogger v0.1" << std::endl;

    Aws::SDKOptions options;
#ifdef ENABLE_DEBUGS
    options.loggingOptions.logLevel         = Aws::Utils::Logging::LogLevel::Debug;
    options.loggingOptions.defaultLogPrefix = "/tmp/cl_aws_";
#endif
    InitAPI(options);
    {
        Aws::Client::ClientConfiguration config;
        config.verifySSL        = true;
        config.connectTimeoutMs = 5000;
        config.caFile           = "/NDS/config/AmazonRootCA.pem";
        // DefaultRetryStrategy is a global retry config for all http requests
        // see - https://github.com/aws/aws-sdk-cpp/blob/main/src/aws-cpp-sdk-core/include/aws/core/client/DefaultRetryStrategy.h#L20
        // default config leads to worker thread blocking for about 6 mins (1 + 10 retries with increasing timeouts with a factor of 25%).
        // This blocking time is very high as we have a single worker thread
        // Reduce the retry to 2, so there will be total of 3 requests made (1 original request + 2 retries)
        // This will reduce the blocking time to 830ms (approx)
        config.retryStrategy    = std::make_shared<Aws::Client::DefaultRetryStrategy>(2);

        CL_LOG_INFO("Cloud Logger v0.1");

        init_logger();

        startService(config);
    }
    Aws::ShutdownAPI(options);

    return 0;
}
