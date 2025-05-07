#include <aws/core/Aws.h>
#include <aws/core/client/ClientConfiguration.h>
#include <aws/core/http/HttpClientFactory.h>
#include <memory>

#include "CloudLogger.h"
#include "Context.h"
#include "LogController.h"

namespace cltest {

class CloudLogger {
    Aws::SDKOptions m_options;
    std::shared_ptr<Context> m_ctx;
    std::shared_ptr<LogController> m_logController;

public:
    CloudLogger()
    {
        init_logger();

        m_options.loggingOptions.logLevel = Aws::Utils::Logging::LogLevel::Debug;
        InitAPI(m_options);
        {
            Aws::Client::ClientConfiguration config;
            config.verifySSL        = false;
            config.connectTimeoutMs = 15000;

            m_ctx = std::make_shared<Context>(config);

            const char* env = getenv("SSL_CERTIFICATE_PATH");
            if (env != NULL) {
                config.caFile = env;
                CL_LOG_DEBUG("caFile {}", config.caFile);
            }

        }
    }

    CloudLogger(const Config& config)
    {
        init_logger();

        m_options.loggingOptions.logLevel = Aws::Utils::Logging::LogLevel::Debug;
        InitAPI(m_options);
        {
            Aws::Client::ClientConfiguration awsConfig;
            awsConfig.verifySSL        = false;
            awsConfig.connectTimeoutMs = 15000;

            m_ctx = std::make_shared<Context>(awsConfig, config);

            const char* env = getenv("SSL_CERTIFICATE_PATH");
            if (env != NULL) {
                awsConfig.caFile = env;
                CL_LOG_DEBUG("caFile {}", awsConfig.caFile);
            }

        }
    }

    std::shared_ptr<LogController> logController()
    {
        if (!m_logController) {
            m_logController = std::make_shared<LogController>(*m_ctx);
        }

        return m_logController;
    }

    Context& context()
    {
        return *m_ctx;
    }

    void run()
    {
        m_ctx->io.run();
    };

    ~CloudLogger()
    {
        Aws::ShutdownAPI(m_options);
    }
};

} // namespace cltest
