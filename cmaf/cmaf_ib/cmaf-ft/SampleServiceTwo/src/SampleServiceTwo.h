/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef SampleServiceTwo_H
#define SampleServiceTwo_H

#include "Service.h"

class SampleServiceTwo : public cmaf::Service
{
public:
    SampleServiceTwo();
    SampleServiceTwo(const SampleServiceTwo& other);
    virtual ~SampleServiceTwo();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);
};

#endif // SampleServiceTwo_H


