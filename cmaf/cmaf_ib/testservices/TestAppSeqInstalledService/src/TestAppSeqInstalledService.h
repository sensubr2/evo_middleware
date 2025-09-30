/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef TESTAPPSEQINSTALLEDSERVICE_H
#define TESTAPPSEQINSTALLEDSERVICE_H

#include "Service.h"

class TestAppSeqInstalledService : public cmaf::Service
{
public:
    TestAppSeqInstalledService();
    TestAppSeqInstalledService(const TestAppSeqInstalledService& other);
    virtual ~TestAppSeqInstalledService();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);
};

#endif // TESTAPPSEQINSTALLEDSERVICE_H


