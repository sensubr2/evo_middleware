/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef TESTASSERVICENOSTARTNOSTOP_H
#define TESTASSERVICENOSTARTNOSTOP_H

#include "Service.h"

class TestASServiceNoStartNoStop : public cmaf::Service
{
public:
    TestASServiceNoStartNoStop();
    TestASServiceNoStartNoStop(const TestASServiceNoStartNoStop& other);
    virtual ~TestASServiceNoStartNoStop();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);
};

#endif // TESTASSERVICENOSTARTNOSTOP_H


