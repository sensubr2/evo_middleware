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

#ifndef AWS_LOGGING_CLIENT_H__
#define AWS_LOGGING_CLIENT_H__

#include <QObject>
#include <QString>
#include <QtNetwork>

#include <aws/cognito-identity/CognitoIdentityClient.h>
#include <aws/cognito-identity/model/GetIdRequest.h>
#include <aws/core/Aws.h>
#include <aws/core/client/ClientConfiguration.h>

#include "LoggingServiceDefines.h"

namespace ACL = Aws::Client;
namespace ACID = Aws::CognitoIdentity;
namespace ACIM = Aws::CognitoIdentity::Model;

class AWSLoggingClient : public QObject {

    Q_OBJECT

public:

    explicit AWSLoggingClient(QObject *parent = nullptr);
    ~AWSLoggingClient();

    /*Setting delivery stream to push records to the server.*/
    void setDeliveryStreamName(QString &deliveryStreamName) {
        m_deliveryStreamName = deliveryStreamName.toStdString().c_str();
    }

    /*Setting identity pool id to fetch the Aws Identity Id.*/
    void setIdentityPoolId(QString &identityPoolId) {
        m_identityPoolId = identityPoolId.toStdString().c_str();
    }

    /*Setting region to fetch the Aws Identity Id.*/
    void setRegion(QString &region) {
        m_region = region.toStdString().c_str();
    }

    void setNetworkStatus(LoggingServiceEnums::eLOGGING_Service_State networkStatus) {
        m_networkStatus = networkStatus;
    }

public slots:
    void AwsInit(void);
    void awsLoggingClientEvent(const QString &daiLogJsonString);

private:

    void AwsEnableUploadRequest(void);
    void AwsDisableUploadRequest(void);
    bool AwsPrepareUploadRecord(void);
    void AwsGetConfiguration(void);
    void AwsGetIdentityId(void);
    void AwsGetCredentials(void);
    void AwsUploadRecord(const QString &log);
    void AwsShutdown(void);

    bool m_isInitSuccess;
    Aws::SDKOptions *m_SDKOptions;
    LoggingServiceEnums::eLOGGING_Service_State m_networkStatus;
    LoggingServiceEnums::eAWS_Client_State m_awsClientState;
    Aws::String m_deliveryStreamName;
    Aws::String m_region;
    Aws::String m_accessKeyId;
    Aws::String m_secretKey;
    Aws::String m_identityPoolId;
    Aws::String m_sessionToken;
    Aws::String m_expirationTime;
    Aws::String m_identityId;

    ACL::ClientConfiguration *m_clientConfiguration;
    ACID::CognitoIdentityClient *m_cognitoIdentityClient;
    ACIM::GetIdRequest *m_getIdRequest;

};

#endif /* AWS_LOGGING_CLIENT_H__ */
