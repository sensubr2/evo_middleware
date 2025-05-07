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

// system includes
#include <asio.hpp>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <system_error>

// filesystem
#include <boost/filesystem.hpp>

// Aws
#include <aws/cognito-identity/CognitoIdentityClient.h>
#include <aws/cognito-identity/CognitoIdentityRequest.h>
#include <aws/core/auth/AWSCredentialsProvider.h>
#include <aws/core/client/ClientConfiguration.h>
#include <aws/identity-management/auth/CognitoCachingCredentialsProvider.h>
#include <aws/identity-management/auth/PersistentCognitoIdentityProvider.h>
#include <aws/s3/S3Client.h>
#include <aws/s3/S3Errors.h>
#include <aws/s3/model/PutObjectRequest.h>

// clooud logger
#include "Context.h"
#include "ControlConfig.h"
#include "CsdsClient.h"
#include "FsUtils.h"
#include "OAuthClient.h"
#include "cloud_logger_common.h"
#include "logger.h"

#define S3_ACCESS_DENIED_RETRY_COUNT 1

class S3Client : public Aws::S3::S3Client {
public:
    S3Client(std::shared_ptr<Aws::Auth::DefaultPersistentCognitoIdentityProvider> identityProvider,
        const std::shared_ptr<Aws::Auth::AWSCredentialsProvider>& credentialsProvider,
        const Aws::Client::ClientConfiguration& awsConfig)
        : Aws::S3::S3Client(credentialsProvider, awsConfig)
        , m_identityProvider(std::move(identityProvider))
    {
        CL_LOG_ENTRY;
        CL_LOG_EXIT;
    }

    void updateLogins(Aws::Map<Aws::String, Aws::Auth::LoginAccessTokens>&& logins)
    {
        CL_LOG_ENTRY;
        if (!logins.empty()) {
            m_identityProvider->ClearLogins();
            m_identityProvider->ClearIdentity();
            m_identityProvider->PersistLogins(logins);
        }
        CL_LOG_EXIT;
    }

private:
    std::shared_ptr<Aws::Auth::DefaultPersistentCognitoIdentityProvider> m_identityProvider;
};

// for testability
class S3ClientFactory {
public:
    virtual std::unique_ptr<S3Client> create(Context& ctx, const Aws::Map<Aws::String, Aws::Auth::LoginAccessTokens>& logins, const std::shared_ptr<CsdsCL>& csds_cl)
    {
        CL_LOG_ENTRY;
        CL_LOG_INFO("AWS region: {}, CognitoPoolId: {}, logins: {}", ctx.awsConfig.region, csds_cl->awsCognitoIdentityPoolId, logins.size());
        auto cognitoIdentityClient = std::make_shared<Aws::CognitoIdentity::CognitoIdentityClient>(ctx.awsConfig);
        auto identityProvider      = std::make_shared<Aws::Auth::DefaultPersistentCognitoIdentityProvider>(csds_cl->awsCognitoIdentityPoolId);

        if (!logins.empty()) {
            identityProvider->ClearLogins();
            identityProvider->ClearIdentity();
            identityProvider->PersistLogins(logins);
        }

        auto cognitoCredentialsProvider = std::make_shared<Aws::Auth::CognitoCachingAuthenticatedCredentialsProvider>(identityProvider, cognitoIdentityClient);
        CL_LOG_EXIT;
        return make_unique<S3Client>(std::move(identityProvider), cognitoCredentialsProvider, ctx.awsConfig);
    }
};

using S3Callback_t = std::function<void(bool)>;

class S3Logger {
    Context& ctx;
    const ControlConfig& m_control;
    std::unique_ptr<OAuthClient> m_oauthClient;
    std::unique_ptr<S3Client> m_awsS3client;
    std::unique_ptr<S3ClientFactory> m_s3clientFactory;
    std::string m_token;
    asio::steady_timer m_retryTimer;

    std::shared_ptr<CsdsCL> m_csds;

public:
    S3Logger(Context& ctx, const ControlConfig& control)
        : ctx(ctx)
        , m_control(control)
        , m_oauthClient(make_unique<OAuthClient>(ctx))
        , m_retryTimer(ctx.io)
    {
    }

    void s3pushAsync(const std::shared_ptr<Command>& cmd, S3Callback_t callback)
    {
        CL_LOG_ENTRY;

        asio::post(ctx.pool, [this, cmd, callback]() {
            s3pushHandler(cmd, callback);
        });
        CL_LOG_EXIT;
    }

    // Function to extract the filename from an absolute path
    static std::string filenameFromAbsPath(const std::string& path)
    {
        // Find the last occurrence of the directory separator character
        size_t pos = path.find_last_of("/\\");

        // Check if a separator was found
        if (pos != std::string::npos) {
            // Return the substring after the last separator
            return path.substr(pos + 1);
        }

        // If no separator was found, the path is already a filename
        return path;
    }

    static std::string key_str(const std::shared_ptr<Command>& cmd)
    {
        auto currentTime = std::chrono::system_clock::now();

        // Convert the time to a time_t object
        std::time_t currentTime_t = std::chrono::system_clock::to_time_t(currentTime);

        // Convert time_t to a struct tm
        std::tm* time = std::localtime(&currentTime_t);

        std::string reason = cmd->reason();
        if (cmd->isCrashReporting()) {
            reason = cmd->process();
        }

        // Format the time as a string
        char buffer[128];
        std::sprintf(buffer, "/%d/%02d/%d/%s/%02d/%02d_", (time->tm_year + 1900), (time->tm_mon + 1), time->tm_mday, reason.c_str(), time->tm_hour, time->tm_min);

        return buffer;
    }

    Aws::S3::Model::PutObjectOutcome s3pushSync(const std::string& filePath, const std::string& s3path)
    {
        int retry             = S3_ACCESS_DENIED_RETRY_COUNT;
        Aws::S3::Model::PutObjectOutcome outcome;
        CL_LOG_ENTRY;

        while (retry >= 0) {

            auto fs = std::make_shared<std::fstream>(filePath, std::ios::in | std::ios::binary);

            Aws::S3::Model::PutObjectRequest request;

            std::stringstream ss;
            std::string key = s3path + filenameFromAbsPath(filePath);
            CL_LOG_INFO("push to s3 key {}", key);

            ss << "\tfileName: " << filePath
               << "\n\tbucket: " << m_csds->awsS3bucket
               << "\n\tkey: " << key
               << std::endl;

            syslog(LOG_INFO, "S3 PutObject %s", ss.str().c_str());

            request.WithBucket(m_csds->awsS3bucket).WithKey(key);
            request.SetBody(fs);

            outcome = m_awsS3client->PutObject(request);

            if (!outcome.IsSuccess()) {
                const auto& error = outcome.GetError();

                CL_LOG_ERROR("S3 PutObject failed, {}, exception {}",
                    error.GetMessage(), error.GetExceptionName());

                syslog(LOG_ERR, "S3 PutObject failed Outcome failed %s, exception %s",
                    error.GetMessage().c_str(), error.GetExceptionName().c_str());

                if (error.GetErrorType() == Aws::S3::S3Errors::ACCESS_DENIED
                    || (error.GetErrorType() == Aws::S3::S3Errors::UNKNOWN
                        && error.GetExceptionName() == "ExpiredToken")) {
                    m_token = m_oauthClient->fetchOAuthSync();
                    m_awsS3client->updateLogins(createLogins(m_token));
                    retry--;
                    continue;
                }
            }
            // for success OR all other errors do not retry
            break;
        }
        CL_LOG_EXIT;
        return outcome;
    }

    // presently the worker thread pool size is 1, so serialization is not required
    // if in future thread pool count is increased, this method will have to be moved under mutex (asio::strand)
    void s3pushHandler(const std::shared_ptr<Command>& cmd, S3Callback_t callback)
    {
        bool pushed        = false;
        std::string folder = cmd->logFolder();
        CL_LOG_ENTRY;

        do {
            if (!m_csds) {
                syslog(LOG_ERR, "invalid csds");
                break;
            }

            if (!m_control.logPushToS3Enabled()) {
                syslog(LOG_INFO, "LOG push is disabled by config");
                break;
            }

            if (!m_control.isNetworkConnected) {
                syslog(LOG_INFO, "network disconnected");
                break;
            }

            if (!m_awsS3client) {
                createS3client();
            }

            if (!m_awsS3client) {
                syslog(LOG_ERR, "awsS3client create failed");
                break;
            }

            std::string s3dir = key_str(cmd);

            // if logs are already pushed & directory is empty
            pushed = true;

            if (!fs::exists(folder)) {
                syslog(LOG_ERR, "Non-existent log folder %s", folder.c_str());
                break;
            }

            if (!fs::is_directory(folder)) {
                CL_LOG_CRITICAL("{} is not a directory", folder);
                break;
            }

            if (fs::is_empty(folder)) {
                CL_LOG_CRITICAL("{} is empty", folder);
                break;
            }

            for (fs::directory_entry& logFile : fs::directory_iterator(folder)) {

                std::string s3path = s3dir + FsUtils::getDirectoryName(logFile.path().string()) + "/";

                // push file to s3
                pushed = s3pushSync(logFile.path().string(), s3path).IsSuccess();

                if (!pushed) {
                    CL_LOG_ERROR("S3 Push failed for {}", logFile.path().string());
                    break;
                }
            }

        } while (false);

        syslog(LOG_INFO, "S3 push status %d", pushed);

        callback(pushed);

        CL_LOG_EXIT;
    }

    void csdsUpdated(std::shared_ptr<CsdsCL>& csds)
    {
        CL_LOG_ENTRY;

        if (!csds) {
            CL_LOG_CRITICAL("Invalid csds");
            return;
        }

        if (m_csds && m_awsS3client) {
            // TODO: discusson on update
            CL_LOG_CRITICAL("CSDS updated after creating s3 client, currently not handled");
            return;
        }

        // set aws region as per csds
        ctx.awsConfig.region = csds->awsRegion;

        m_csds = csds;

        CL_LOG_EXIT;
    }

    Aws::Map<Aws::String, Aws::Auth::LoginAccessTokens> createLogins(const std::string& token)
    {
        if (!token.empty()) {
            Aws::Auth::LoginAccessTokens loginAccessTokens;
            loginAccessTokens.accessToken = token;

            return Aws::Map<Aws::String, Aws::Auth::LoginAccessTokens> { { m_csds->awsCognitoIdentityProviderId, loginAccessTokens } };
        }

        return Aws::Map<Aws::String, Aws::Auth::LoginAccessTokens> {};
    }

    void createS3client()
    {
        CL_LOG_ENTRY;

        if (!m_csds) {
            CL_LOG_DEBUG("Cognito pool id is invalid");
            return;
        }

        if (!m_s3clientFactory) {
            m_s3clientFactory = make_unique<S3ClientFactory>();
        }

        auto logins = createLogins(m_token);

        m_awsS3client = m_s3clientFactory->create(ctx, logins, m_csds);

        CL_LOG_INFO("aws s3client created, isValid ? {} ", static_cast<bool>(m_awsS3client));

        CL_LOG_EXIT;
    }
};
