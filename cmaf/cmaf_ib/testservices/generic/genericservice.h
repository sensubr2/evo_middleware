#ifndef GENERICSERVICE_H
#define GENERICSERVICE_H

#include "Service.h"

#include <QTimer>

class GenericService : public cmaf::Service
{
    Q_OBJECT

public:
    GenericService();
    GenericService(const GenericService& other);
    virtual ~GenericService();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);

private slots:
    void toto();
    void stopUI();
    void stopService();

private:
    QTimer *m_timer;
    int m_timeoutCount;
    QTimer *m_timer1;
};

#endif // GENERICSERVICE_H
