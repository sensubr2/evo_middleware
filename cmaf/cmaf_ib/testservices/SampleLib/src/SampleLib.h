/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef SAMPLELIB_H
#define SAMPLELIB_H

#include "Service.h"

class SampleLib : public cmaf::Service
{
public:
    SampleLib();
    SampleLib(const SampleLib& other);
    virtual ~SampleLib();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);
};

#endif // SAMPLELIB_H


