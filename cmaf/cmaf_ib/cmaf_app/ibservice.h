/*
 * Copyright Synamedia, All rights reserved
 */


#ifndef IBSERVICE_H
#define IBSERVICE_H

#include "Service.h"

using namespace cmaf;

class IbService : public Service
{
public:
    IbService();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);


private:
    int m_startCounter;
    bool m_isStarted;
};

#endif // IBSERVICE_H
