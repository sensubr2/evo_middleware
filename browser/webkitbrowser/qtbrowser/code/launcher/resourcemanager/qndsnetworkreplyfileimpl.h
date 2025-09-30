

#ifndef _QNDSNETWORKREPLYFILEIMPL_H
#define _QNDSNETWORKREPLYFILEIMPL_H


#include "qnetworkreply.h"
#include "qnetworkaccessmanager.h"
#include <QFile>
#ifndef ENABLE_QT5
#include <QAbstractFileEngine>
#endif /* !ENABLE_QT5 */
#include "EvoFile.h"

QT_BEGIN_NAMESPACE

class QNDSNetworkReplyFileImpl: public QNetworkReply
{
    Q_OBJECT
public:
    QNDSNetworkReplyFileImpl(QObject *networkReplyFileRoot,
                             const QNetworkRequest &nwRequest,
                             const QNetworkAccessManager::Operation nwAccessMethod);
    ~QNDSNetworkReplyFileImpl();
    virtual void abort();

    // reimplemented from QNetworkReply
    virtual void close();
    virtual qint64 bytesAvailable() const;
    virtual bool isSequential () const;
    qint64 size() const;

    virtual qint64 readData(char *data, qint64 maxlen);

private:
    WKFILE_HANDLE ndsFileHandle;
};

QT_END_NAMESPACE

#endif // _QNDSNETWORKREPLYFILEIMPL_H
