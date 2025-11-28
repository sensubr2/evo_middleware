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
*  Task/Module Name    :  CMAF Service Base Class
*  File Name           :  Service.h
*  Author              :  Mock Generator
*  Originated          :
*
*  Description         :  Mock header for cmaf::Service base class used by
*                         LoggingService and other CMAF services.
*
******************************************************************************/

#ifndef CMAF_SERVICE_H
#define CMAF_SERVICE_H

#include <QObject>
#include <QString>
#include <QByteArray>

namespace cmaf {

/**
 * @brief Base service class for CMAF services
 * 
 * This is a mock implementation of the cmaf::Service base class
 * that provides the interface for CMAF microservices.
 */
class Service : public QObject
{
    Q_OBJECT

public:
    explicit Service(QObject *parent = nullptr);
    virtual ~Service();

    /**
     * @brief Called when the service should start its operations
     */
    virtual void onStart() = 0;

    /**
     * @brief Called when the service should stop its operations
     */
    virtual void onStop() = 0;

    /**
     * @brief Receive string-based messages
     * @param type Message type identifier
     * @param senderName Name of the message sender
     * @param string1 First string parameter
     * @param string2 Second string parameter
     */
    virtual void receive(const QString& type,
                        const QString& senderName,
                        const QString& string1,
                        const QString& string2) = 0;

    /**
     * @brief Receive binary payload messages
     * @param type Message type identifier
     * @param senderName Name of the message sender
     * @param binaryPayload Binary data payload
     */
    virtual void receive(const QString& type,
                        const QString& senderName,
                        const QByteArray& binaryPayload) = 0;

protected:
    bool m_isStarted;
    QString m_serviceName;
};

} // namespace cmaf

#endif // CMAF_SERVICE_H