/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef SampleServiceOne_H
#define SampleServiceOne_H

#include "Service.h"

class SampleServiceOne : public cmaf::Service
{
public:
    SampleServiceOne();
    SampleServiceOne(const SampleServiceOne& other);
    virtual ~SampleServiceOne();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);
};

#endif // SampleServiceOne_H


