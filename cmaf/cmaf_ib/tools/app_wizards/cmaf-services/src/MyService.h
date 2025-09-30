/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef %ProjectName:u%_H
#define %ProjectName:u%_H

#include "Service.h"

class %ProjectName% : public cmaf::Service
{
public:
    %ProjectName%();
    %ProjectName%(const %ProjectName%& other);
    virtual ~%ProjectName%();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);
};

#endif // %ProjectName:u%_H

