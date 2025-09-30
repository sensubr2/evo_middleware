/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef BLINKLAUNCHER_H
#define BLINKLAUNCHER_H

#include <cmaf/Service.h>

class IweInit : public cmaf::Service
{
public:
    IweInit();
    IweInit(const IweInit& other);
    virtual ~IweInit();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);
};

#endif // BLINKBROWSERSERVICE_H


