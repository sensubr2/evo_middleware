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
*  Task/Module Name    :  CMAF Service Mock
*  File Name           :  ServiceMock.h
*  Author              :  Mock Generator
*  Originated          :
*
*  Description         :  Mock class for cmaf::Service providing test doubles
*                         for unit testing of CMAF services.
*
******************************************************************************/

#ifndef CMAF_SERVICE_MOCK_H
#define CMAF_SERVICE_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <QObject>
#include <QString>
#include <QByteArray>

#include "Service.h"
#include "EvoMockBase.h"

using namespace ::testing;

namespace cmaf {

/**
 * @brief Mock class for cmaf::Service
 * 
 * This mock provides test doubles for the cmaf::Service base class,
 * allowing for controlled testing of service lifecycle and message handling.
 * Inherits from EvoModuleMock for integration with the test framework.
 */
class ServiceMock : public EvoModuleMock, public Service
{
    Q_OBJECT

public:
    explicit ServiceMock(QObject *parent = nullptr);
    virtual ~ServiceMock();

    // Mock methods for pure virtual functions
    MOCK_METHOD(void, onStart, (), (override));
    MOCK_METHOD(void, onStop, (), (override));
    
    MOCK_METHOD(void, receive, 
                (const QString& type, const QString& senderName, 
                 const QString& string1, const QString& string2), 
                (override));
    
    MOCK_METHOD(void, receive, 
                (const QString& type, const QString& senderName, 
                 const QByteArray& binaryPayload), 
                (override));

    // Helper methods for testing
    void setStarted(bool started) { m_isStarted = started; }
    bool isStarted() const { return m_isStarted; }
    void setServiceName(const QString& name) { m_serviceName = name; }
    QString getServiceName() const { return m_serviceName; }
};

} // namespace cmaf

#endif // CMAF_SERVICE_MOCK_H