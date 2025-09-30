

#ifndef _QNDSRESOURCEMANAGER_H_
#define _QNDSRESOURCEMANAGER_H_

#include "qnetworkreply.h"
#include "qnetworkaccessmanager.h"


QT_BEGIN_NAMESPACE

class QNDSResourceManager : public QNetworkAccessManager
{
    Q_OBJECT

public:
    explicit QNDSResourceManager(QObject *resourceManagerParent = 0);
    ~QNDSResourceManager();

protected:
    virtual QNetworkReply *createRequest(Operation op, const QNetworkRequest &request,
                                         QIODevice *outgoingData = 0);
};

class EvoWhitelistNetworkReply: public QNetworkReply
{
    Q_OBJECT
public:
    EvoWhitelistNetworkReply(QObject *whitelistHandlerParent, const QNetworkRequest &nwRequest);
    ~EvoWhitelistNetworkReply();

    virtual void abort(){};
    virtual qint64 readData(char *data, qint64 maxlen){return 0;};
};

QT_END_NAMESPACE

#endif // _QNDSRESOURCEMANAGER_H_




