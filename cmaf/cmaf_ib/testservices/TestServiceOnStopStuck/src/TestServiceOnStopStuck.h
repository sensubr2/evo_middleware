/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef TestServiceOnStopStuck_H
#define TestServiceOnStopStuck_H

#include "Service.h"

class TestServiceOnStopStuck : public cmaf::Service
{
public:
    TestServiceOnStopStuck();
    TestServiceOnStopStuck(const TestServiceOnStopStuck& other);
    virtual ~TestServiceOnStopStuck();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);
};

#endif // TestServiceOnStopStuck_H


