/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Clarissa Logging Proxy
*  File Name           :  TokenProvider.h
*  Author              :  Ruchi Gupta
*  Originated          :  24/03/22
*
*  Description         :  This class is responsible for ffor providing token
*                         parameters
*
******************************************************************************/
#ifndef TOKEN_PROVIDER_H_
#define TOKEN_PROVIDER_H_

#include <memory>
#include <string>

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QThread>

#include "ccl/TokenSupplier.h"

class TokenProvider : public QObject, public CCL::TokenSupplier {
    using TokenRequestCb = std::function<void(const CCL::TokenRequest*)>;

    Q_OBJECT

public:
    TokenProvider()
           :m_token(""),
            m_networkManager(nullptr),
            m_isTokenValid(false)
       {
       }

    std::shared_ptr<CCL::TokenRequest> generateTokenAsync(TokenRequestCb cb) override
    {
        std::shared_ptr<CCL::TokenRequest> req;

        bool mo_res = QMetaObject::invokeMethod(this,
            "proxy_generateTokenAsync",
            Qt::ConnectionType::BlockingQueuedConnection,
            Q_RETURN_ARG(std::shared_ptr<CCL::TokenRequest>, req),
            Q_ARG(TokenRequestCb, cb));

        qDebug() << Q_FUNC_INFO << " : " << req.get() << " ? " << mo_res;
        return req;
    }

    Q_INVOKABLE std::shared_ptr<CCL::TokenRequest> proxy_generateTokenAsync(TokenRequestCb cb);

    void setToken(const std::string& token)
    {
        m_token = token;
        m_isTokenValid = true;
    }

    void setNetworkAccessManager(QNetworkAccessManager* nwManagerInstance)
    {
        m_networkManager = nwManagerInstance;
    }

    bool isTokenValid(void)
    {
        return m_isTokenValid;
    }

    std::string softwareId() const override
    {
        return m_softwareId;
    }

    std::string scope() const override
    {
        return m_scope;
    };

    std::string issuer() const override
    {
        return m_issuer;
    }

    std::string persistedClientIdFilePath() const override
    {
        return m_persistedClientIdFilePath;
    }

    void setSoftwareId(const QString& softwareId)
    {
        m_softwareId = softwareId.toStdString();
    }

    void setScope(const QString& scope)
    {
        m_scope = scope.toStdString();
    }

    void setIssuer(const QString& issuer)
    {
        m_issuer = issuer.toStdString();
    }

    void setPersistedClientIdFilePath(const QString& filePath)
    {
        m_persistedClientIdFilePath = filePath.toStdString();
    }

    virtual  ~TokenProvider()
     {}

private:
    std::string m_token;
    std::string m_softwareId;
    std::string m_scope;
    std::string m_issuer;
    std::string m_persistedClientIdFilePath;

    QNetworkAccessManager *m_networkManager;
    bool m_isTokenValid;
};

class QTokenRequest : public CCL::TokenRequest {
    using Status = CCL::TokenRequest::Status;

public:
    QTokenRequest(QNetworkReply* reply, std::function<void(const TokenRequest*)> cb)
        : m_reply(reply)
        , m_status(Status::Running)
        , m_httpCode(0)
    {
        QObject::connect(reply, &QNetworkReply::finished, [cb, this]() {
            if (m_reply->error() == QNetworkReply::NoError) {
                m_status = Status::Error;

                m_httpCode = m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                auto reply = m_reply->readAll();

                // Success
                if (m_httpCode == 200) {
                    // json parse error handling
                    QJsonParseError err;
                    auto resp = QJsonDocument::fromJson(reply, &err);

                    if (err.error == QJsonParseError::NoError) {
                        // success
                        auto json = resp.object();
                        auto tokenValue = json["access_token"];

                        if (tokenValue.isString()) {
                            m_token = tokenValue.toString().toStdString();
                            m_status = Status::Success;
                        } else {
                            m_errorMessage = "Server error, MT SaaS token should be string";
                        }
                    } else {
                        // json parse failed
                        m_errorMessage = "Json parse error, " + err.errorString().toStdString();
                    }
                } else {
                    m_errorMessage = m_reply->errorString().toStdString();
                }
            } else if (m_reply->error() == QNetworkReply::OperationCanceledError) {
                m_status = Status::Aborted;
                m_errorMessage = m_reply->errorString().toStdString();
            } else {
                // Failure
                m_status = Status::Error;
                m_errorMessage = m_reply->errorString().toStdString();
            }

            cb(this);
        });
    }

    virtual ~QTokenRequest()
    {
        if (m_reply != nullptr) {
            qDebug() << "QNetwork request is valid, sync destroy\n";
            Qt::ConnectionType type = Qt::AutoConnection;
            if (m_reply->thread() != QThread::currentThread()) {
                type = Qt::ConnectionType::BlockingQueuedConnection;
            }
            bool res = QMetaObject::invokeMethod(m_reply, "deleteLater", type);
            qDebug() << "Done " << Q_FUNC_INFO << " ? " << res;
        }
    }

    Status status() const override { return m_status; }

    void abort() override
    {
        qDebug() << Q_FUNC_INFO;
        if (m_reply) {
            bool res = QMetaObject::invokeMethod(m_reply, "abort", Qt::ConnectionType::BlockingQueuedConnection);
            qDebug() << "Done Abort res: " << res;
        }
    }

    std::string token() const override { return m_token; }

    std::string errorMessage() const override { return m_errorMessage; }

private:
    QNetworkReply* m_reply;
    std::string m_errorMessage;
    Status m_status;
    int m_httpCode;
    std::string m_token;
};
#endif

