/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  AWS Logging Client
*  File Name           :  AWSLoggingClient.cpp
*  Author              :  Prashanth Rajashekar
*  Originated          :  25/06/2020
*
*  Description         :  This is responsible for AWS DAI logs.
*                      :
******************************************************************************/

#include <QObject>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QtNetwork/QNetworkAccessManager>
#include <QDateTime>

#include <aws/cognito-identity/model/GetIdResult.h>
#include <aws/cognito-identity/model/GetCredentialsForIdentityRequest.h>
#include <aws/cognito-identity/model/GetCredentialsForIdentityResult.h>

#include <aws/core/Aws.h>
#include <aws/core/auth/AWSCredentials.h>
#include <aws/core/client/ClientConfiguration.h>
#include <aws/core/utils/Outcome.h>

#include <aws/firehose/FirehoseClient.h>
#include <aws/firehose/model/PutRecordRequest.h>

#include "AWSLoggingClient.h"

namespace AFHM = Aws::Firehose::Model;
namespace AFH = Aws::Firehose;
namespace AHTTP = Aws::Http;
namespace AAUTH = Aws::Auth;

AWSLoggingClient::AWSLoggingClient(QObject *parent) : QObject(parent),
                                          m_isInitSuccess(false),
                                          m_SDKOptions(NULL),
                                          m_networkStatus(LoggingServiceEnums::STATE_IDLE),
                                          m_awsClientState(LoggingServiceEnums::STATE_UNDEF),
                                          m_deliveryStreamName(EMPTY_STRING),
                                          m_region(EMPTY_STRING),
                                          m_accessKeyId(EMPTY_STRING),
                                          m_secretKey(EMPTY_STRING),
                                          m_identityPoolId(EMPTY_STRING),
                                          m_sessionToken(EMPTY_STRING),
                                          m_expirationTime(EMPTY_STRING),
                                          m_identityId(EMPTY_STRING),
                                          m_clientConfiguration(NULL),
                                          m_cognitoIdentityClient(NULL),
                                          m_getIdRequest(NULL)
{
    qDebug() << "AWSLoggingClient::AWSLoggingClient()";

    m_SDKOptions = Aws::New<Aws::SDKOptions>("SDKOptions");
}

AWSLoggingClient::~AWSLoggingClient()
{
    qDebug() << "AWSLoggingClient::~AWSLoggingClient()" ;

    AwsShutdown();

    if (m_SDKOptions != NULL)
    {
        Aws::Delete<Aws::SDKOptions>(m_SDKOptions);
    }

    if (m_clientConfiguration != NULL)
    {
        Aws::Delete<ACL::ClientConfiguration>(m_clientConfiguration);
    }

    if (m_cognitoIdentityClient != NULL)
    {
        Aws::Delete<ACID::CognitoIdentityClient>(m_cognitoIdentityClient);
    }

    if (m_getIdRequest != NULL)
    {
        Aws::Delete<ACIM::GetIdRequest>(m_getIdRequest);
    }

}

void AWSLoggingClient::AwsInit(void)
{

    m_SDKOptions->loggingOptions.logLevel = Aws::Utils::Logging::LogLevel::Trace;
    Aws::InitAPI(*m_SDKOptions);

    /*Initialize Aws::Client::ClientConfiguration with region,
      connectTimeoutMs and verifySSL*/
    m_clientConfiguration = Aws::New<ACL::ClientConfiguration>("ClientConfiguration");

    m_clientConfiguration->region = m_region;

    m_clientConfiguration->connectTimeoutMs
                                 = AWS_CLIENT_CONNECTION_TIMEOUT_MILLI_SECONDS;
    m_clientConfiguration->verifySSL = false;

    m_cognitoIdentityClient = Aws::New<ACID::CognitoIdentityClient>("CognitoIdentityClient", *m_clientConfiguration);

    m_getIdRequest = Aws::New<ACIM::GetIdRequest>("GetIdRequest");

    m_getIdRequest->SetIdentityPoolId(m_identityPoolId);

    AwsEnableUploadRequest();
    AwsPrepareUploadRecord();
}

void AWSLoggingClient::AwsEnableUploadRequest()
{
    m_awsClientState = LoggingServiceEnums::STATE_INIT_SUCCESS;
    m_isInitSuccess = true;
}

void AWSLoggingClient::AwsDisableUploadRequest()
{
    m_awsClientState = LoggingServiceEnums::STATE_UNDEF;
    m_isInitSuccess = false;
}

bool AWSLoggingClient::AwsPrepareUploadRecord()
{
    bool status = false;

    if (m_networkStatus == LoggingServiceEnums::STATE_CONNECTED)
    {
        qDebug() <<  "AwsPrepareUploadRecord : Device is in Connected mode";
        status = true;
        m_awsClientState = LoggingServiceEnums::STATE_NETWORK_STATUS_CONNECTED;
        /* if device is in connected mode, go for getting the
            client configuration, identity id and Credentials */
        AwsGetIdentityId();
        AwsGetCredentials();
    }
    else if (m_networkStatus == LoggingServiceEnums::STATE_DISCONNECTED)
    {
        qDebug() << "AwsPrepareUploadRecord : Device is in Disconnected mode";
    }
    else if (m_networkStatus == LoggingServiceEnums::STATE_IDLE)
    {
        qDebug() <<  "AwsPrepareUploadRecord : Device is in Idle mode";
    }
    return status;
}

void AWSLoggingClient::AwsShutdown()
{
    qDebug() << "AWSLoggingClient::AwsShutdown()";
    Aws::ShutdownAPI(*m_SDKOptions);
}

void AWSLoggingClient::AwsGetIdentityId() {
    qDebug() << "AWSLoggingClient::AwsGetIdentityId() Entry";

    if (!m_isInitSuccess) {
        qDebug() << "AWSLoggingClient::AwsGetIdentityId() : m_isInitSuccess "
                 << m_isInitSuccess;
        return;
    }

    if (m_awsClientState == LoggingServiceEnums::STATE_NETWORK_STATUS_CONNECTED) {

        ACIM::GetIdOutcome identityOutcome = m_cognitoIdentityClient->GetId(*m_getIdRequest);

        if (identityOutcome.IsSuccess()) {

            m_identityId = identityOutcome.GetResult().GetIdentityId();
            m_awsClientState = LoggingServiceEnums::STATE_IDENTITY_SUCCESS;

            qDebug() << "AwsGetIdentityId:  m_IdentityId = " << m_identityId.c_str();

        } else {

            AwsDisableUploadRequest();

            Aws::String identityExceptionName
                                   = identityOutcome.GetError().GetExceptionName();
            Aws::String identityErrorMsg = identityOutcome.GetError().GetMessage();
            ACID::CognitoIdentityErrors identityErrorType
                                       = identityOutcome.GetError().GetErrorType();
            AHTTP::HttpResponseCode identityResponseCode
                                    = identityOutcome.GetError().GetResponseCode();
            bool identityErrRetry = identityOutcome.GetError().ShouldRetry();

            qDebug() << "AWSLoggingClient::AwsGetIdentityId(): Error";
            qDebug() << "AWSLoggingClient::AwsGetIdentityId(): ExceptionName : "
                      << identityExceptionName.c_str();
            qDebug() << "AWSLoggingClient::AwsGetIdentityId(): ErrorMsg : "
                     << identityErrorMsg.c_str();
            qDebug() << "AWSLoggingClient::AwsGetIdentityId(): ErrorType : "
                     << static_cast<qint32>(identityErrorType);
            qDebug() << "AWSLoggingClient::AwsGetIdentityId(): ResponseCode : "
                     << static_cast<qint32>(identityResponseCode);
            qDebug() << "AWSLoggingClient::AwsGetIdentityId(): Retry : " << identityErrRetry;
        }
    } else {
        AwsDisableUploadRequest();
        qDebug() << "AWSLoggingClient::AwsGetIdentityId() Failed" ;
    }

    qDebug() << "AWSLoggingClient::AwsGetIdentityId() Exit";
    return;
}

void AWSLoggingClient::AwsGetCredentials() {
    qDebug() << "AWSLoggingClient::AwsGetCredentials() Entry" ;

    if (!m_isInitSuccess) {
        qDebug() << "AWSLoggingClient::AwsGetCredentials() : "
                 << "m_isInitSuccess " << m_isInitSuccess;
        return;
    }

    if (m_awsClientState >= LoggingServiceEnums::STATE_IDENTITY_SUCCESS) {

        ACIM::GetCredentialsForIdentityRequest *pGetCredentialsForIdentityRequest
                                             = Aws::New<ACIM::GetCredentialsForIdentityRequest>("GetCredentialsForIdentityRequest");

        pGetCredentialsForIdentityRequest->SetIdentityId(m_identityId);

        ACIM::GetCredentialsForIdentityOutcome getCredentialsForIdentityOutcome
                              = m_cognitoIdentityClient->GetCredentialsForIdentity
                              (*pGetCredentialsForIdentityRequest);

        if (getCredentialsForIdentityOutcome.IsSuccess()) {
            ACIM::Credentials credentials = getCredentialsForIdentityOutcome
                                                     .GetResult().GetCredentials();

            m_accessKeyId = credentials.GetAccessKeyId();
            qDebug() << "AWSLoggingClient::AwsGetCredentials() : "
                     << "accessKeyId = " << m_accessKeyId.c_str();

            m_secretKey = credentials.GetSecretKey();
            qDebug() << "AWSLoggingClient::AwsGetCredentials() : "
                     << "secretKey = " << m_secretKey.c_str();

            m_sessionToken = credentials.GetSessionToken();
            qDebug() << "AWSLoggingClient::AwsGetCredentials() : "
                     << "sessionToken = " << m_sessionToken.c_str();

            m_expirationTime = credentials.GetExpiration()
                        .ToLocalTimeString(Aws::Utils::DateFormat::RFC822);
            qDebug() << "AWSLoggingClient::AwsGetCredentials() : m_expirationTime "
                      << "DateFormat::RFC822  = " << m_expirationTime.c_str();

            m_awsClientState = LoggingServiceEnums::STATE_CREDENTIALS_SUCCESS;

        } else {

            AwsDisableUploadRequest();

            Aws::String credentialsExceptionName
                  = getCredentialsForIdentityOutcome.GetError().GetExceptionName();
            Aws::String credentialsErrorMsg
                        = getCredentialsForIdentityOutcome.GetError().GetMessage();
            ACID::CognitoIdentityErrors credentialsErrorType
                      = getCredentialsForIdentityOutcome.GetError().GetErrorType();
            AHTTP::HttpResponseCode credentialsResponseCode
                   = getCredentialsForIdentityOutcome.GetError().GetResponseCode();
            bool credentialsErrRetry = getCredentialsForIdentityOutcome
                                                         .GetError().ShouldRetry();

            qDebug() << "AWSLoggingClient::AwsGetCredentials(): Error";
            qDebug() << "AWSLoggingClient::AwsGetCredentials(): ExceptionName : "
                                            << credentialsExceptionName.c_str();
            qDebug() << "AWSLoggingClient::AwsGetCredentials(): ErrorMsg : "
                                                  << credentialsErrorMsg.c_str();
            qDebug() << "AWSLoggingClient::AwsGetCredentials(): ErrorType : "
                                    << static_cast<qint32>(credentialsErrorType);
            qDebug() << "AWSLoggingClient::AwsGetCredentials(): ResponseCode : "
                                 << static_cast<qint32>(credentialsResponseCode);
            qDebug() << "AWSLoggingClient::AwsGetCredentials(): Retry : " << credentialsErrRetry;
        }
        Aws::Delete<ACIM::GetCredentialsForIdentityRequest>(pGetCredentialsForIdentityRequest);
      } else {
         AwsDisableUploadRequest();
         qDebug() << "AWSLoggingClient::AwsGetCredentials() Failed";
    }
    qDebug() << "AWSLoggingClient::AwsGetCredesntials() Exit";
}


void AWSLoggingClient::AwsUploadRecord(const QString &log)
{
    qDebug() << "AWSLoggingClient::AwsUploadRecord() Entry" ;

    if (!m_isInitSuccess && !AwsPrepareUploadRecord()
           && m_awsClientState == LoggingServiceEnums::STATE_CREDENTIALS_SUCCESS)
    {
        qDebug() << "AwsUploadRecord:  Failed";
        return;
    }

    qint64 currentTimeInMilliSeconds = QDateTime::currentMSecsSinceEpoch();
    QDateTime expirationDateTime = QDateTime::fromString(
                                   m_expirationTime.c_str(),
                                   AWS_CLIENT_DATE_TIME_FORMAT);
    qint64 expirationTimeInMilliSeconds = expirationDateTime.currentMSecsSinceEpoch();

    /*
    Suppose ad report record came at edge of expiration time,
    It will fail to push record in amazon server. To push the record
    gracefully in server, subtracting 5 seconds from expiration time.
    */
    expirationTimeInMilliSeconds -= AWS_CLIENT_CREDENTIALS_EXPIRATION_TIME_BUFFER;

    if (expirationTimeInMilliSeconds < currentTimeInMilliSeconds)  {

        /* Expiration time is not greater than current time,
           Credentials are expired. Try acquiring the credentials again */
        qDebug() << "AWSLoggingClient::AwsUploadRecord(): On Credential Expiry,"
                 << "AwsGetCredentials() is called again to refresh the credentials";
        AwsGetCredentials();
    }
    else {
            qDebug() << "AWSLoggingClient::AwsUploadRecord() : Credentials are not expired.";
    }

    qDebug() << "**** AwsUploadRecord: Create FirehoseClient and put record ***";

    AAUTH::AWSCredentials *pAWSCredentials
                 = Aws::New<AAUTH::AWSCredentials>("AWSCredentials", m_accessKeyId, m_secretKey, m_sessionToken);

    AFH::FirehoseClient *pFirehoseClient = Aws::New<AFH::FirehoseClient>("FirehoseClient", *pAWSCredentials, *m_clientConfiguration);

    AFHM::PutRecordRequest *pPutRecordRequest = Aws::New<AFHM::PutRecordRequest>("PutRecordRequest");

    pPutRecordRequest->SetDeliveryStreamName(m_deliveryStreamName);

    std::string data = log.toStdString();
    qDebug() << "AWSLoggingClient::AwsUploadRecord() :  Data : " <<QString::fromUtf8(data.c_str());

    AFHM::Record *pRecord = Aws::New<AFHM::Record>("Record");

    pRecord->SetData(Aws::Utils::ByteBuffer(reinterpret_cast<const unsigned char*>
                                                   (data.c_str()), data.length()));
    pPutRecordRequest->SetRecord(*pRecord);

    AFHM::PutRecordOutcome putRecordOutcome = pFirehoseClient->PutRecord(*pPutRecordRequest);

    if (putRecordOutcome.IsSuccess()) {
        Aws::String recordId = putRecordOutcome.GetResult().GetRecordId();
        qDebug() << "AWSLoggingClient::AwsUploadRecord() :  Success";
        qDebug() << "AWSLoggingClient::AwsUploadRecord() :  recordId : "
                 << QString::fromUtf8(recordId.c_str());
        m_awsClientState = LoggingServiceEnums::STATE_UPLOAD_RECORD_SUCCESS;
    } else {
        Aws::String recordExceptionName = putRecordOutcome.GetError().GetExceptionName();
        Aws::String recordErrorMsg = putRecordOutcome.GetError().GetMessage();
        AFH::FirehoseErrors recordErrorType = putRecordOutcome.GetError().GetErrorType();
        AHTTP::HttpResponseCode recordResponseCode = putRecordOutcome.GetError().GetResponseCode();
        bool recordErrRetry = putRecordOutcome.GetError().ShouldRetry();

        if (recordErrRetry) {
            qDebug() << "AWSLoggingClient::AwsUploadRecord() : Error is Retryable";
        } else {
            qDebug() << "AWSLoggingClient::AwsUploadRecord() : Error is Non Retryable";
        }

        if (static_cast<qint32>(recordResponseCode) >= AWS_CLIENT_ERROR_RESPONSE_CODE_REDIRECT &&
               static_cast<qint32>(recordResponseCode) < AWS_CLIENT_ERROR_RESPONSE_CODE_CLIENT_ERROR) {
            qDebug() << "AWSLoggingClient::AwsUploadRecord() : Error is a Redirection Error "
                     <<  "- Response code - " << static_cast<qint32>(recordResponseCode);
        } else if (static_cast<qint32>(recordResponseCode) >= AWS_CLIENT_ERROR_RESPONSE_CODE_CLIENT_ERROR &&
                       static_cast<qint32>(recordResponseCode) < AWS_CLIENT_ERROR_RESPONSE_CODE_SERVER_ERROR) {
            qDebug() << "AWSLoggingClient::AwsUploadRecord() : Error is a Client Error "
                     << "- Response code - " << static_cast<qint32>(recordResponseCode);
        } else if (static_cast<qint32>(recordResponseCode) >= AWS_CLIENT_ERROR_RESPONSE_CODE_SERVER_ERROR) {
            qDebug() << "AWSLoggingClient::AwsUploadRecord() : Error is a Server Error"
                     <<  "- Response code - " << static_cast<qint32>(recordResponseCode);
        }

        qDebug() << "AWSLoggingClient::AwsUploadRecord() : ExceptionName : "
                 << QString::fromUtf8(recordExceptionName.c_str());
        qDebug() << "AWSLoggingClient::AwsUploadRecord() : ErrorMsg : "
                 << QString::fromUtf8(recordErrorMsg.c_str());
        qDebug() << "AWSLoggingClient::AwsUploadRecord() : ErrorType : "
                 << static_cast<qint32>(recordErrorType);

    }

    Aws::Delete<AAUTH::AWSCredentials>(pAWSCredentials);
    Aws::Delete<AFH::FirehoseClient>(pFirehoseClient);
    Aws::Delete<AFHM::PutRecordRequest>(pPutRecordRequest);
    Aws::Delete<AFHM::Record>(pRecord);

    qDebug() << "AWSLoggingClient::AwsUploadRecord() Exit" ;
}

void AWSLoggingClient::awsLoggingClientEvent(const QString &daiLogJsonString) {

    if (m_networkStatus == LoggingServiceEnums::STATE_CONNECTED) {

        qDebug() <<  "AwsPrepareUploadRecord : Device is in Connected mode";
        /*Next Sprint user story : while bootup time failed to fetch credentials,
          Try to retry credentals here before upload record.*/
        qDebug() <<  "Below debug should be removed after above user story implementation.";
        qDebug() <<  "Next Sprint user story : while bootup time failed to fetch credentials,";
        qDebug() <<  "Try to retry credentals here before upload record.";

        if (m_awsClientState >= LoggingServiceEnums::STATE_CREDENTIALS_SUCCESS) {
            m_awsClientState = LoggingServiceEnums::STATE_CREDENTIALS_SUCCESS;
            AwsUploadRecord(daiLogJsonString.toStdString().c_str());
        }
    } else {
        qDebug() << "AWSLoggingClient::awsLoggingClientEvent() : "
                 << "AwsUploadRecord  failed because Device is in disconnected mode";
    }
}

