#include "QtCore/qdatetime.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QFileInfo>
#include <QDebug>
#include "wkcommon.h"
#include "wkdebug.h"
#include "qndsnetworkreplyfileimpl.h"

QT_BEGIN_NAMESPACE

#define WK_DBG(x)               WK_NETWORK_DEBUG(x)
#define INVOKE_QUEUED_METHOD(x) QMetaObject::invokeMethod(this, x, Qt::QueuedConnection);


QNDSNetworkReplyFileImpl::QNDSNetworkReplyFileImpl(QObject *networkReplyFileRoot,
                                                   const QNetworkRequest &nwRequest,
                                                   const QNetworkAccessManager::Operation nwAccessMethod)
                                    : QNetworkReply(networkReplyFileRoot),
                                      ndsFileHandle(0)
{
    QUrl sourceUrl = nwRequest.url();
    WKFILE_STATUS status = WKFILE_ERROR;
    WKFILE_OPEN_PARAMS params = {0};
    QNetworkReply::NetworkError networkError;
    QByteArray fileName = sourceUrl.toLocalFile().toUtf8();
    QString message;

    setRequest(nwRequest);
    setOperation(nwAccessMethod);
    setUrl(sourceUrl);

    WK_DBG(("QNDSNetworkReplyFileImpl: sourceUrl is [%s]",
        qPrintable(sourceUrl.toString(QUrl::None))));

    setFinished(true);

    QNetworkReply::open(QIODevice::ReadOnly);

    WK_DBG(("QNDSNetworkReplyFileImpl: scheme[%s] hasquery[%d] hasfragment[%d] host[%s] path[%s]",
        qPrintable(sourceUrl.scheme()),
        sourceUrl.hasQuery(),
        sourceUrl.hasFragment(),
        qPrintable(sourceUrl.host()),
        qPrintable(sourceUrl.path())));

    if (!sourceUrl.host().isEmpty()) {
        QString arg1 = QString(QLatin1String("Invalid host (not a file) - %1")).arg(sourceUrl.toString());
        message = QCoreApplication::translate("QNetworkAccessFileBackend", arg1.toLocal8Bit().data());
        networkError = QNetworkReply::ProtocolInvalidOperationError;
        WK_ERROR_DBG(("QNDSNetworkReplyFileImpl: host() unempty"));
    } else {
        params.fileName = fileName.constData();
        params.openMode = WKFILE_MODE_RD;

        WK_DBG(("QNDSNetworkReplyFileImpl: file name [%s]",
            qPrintable(sourceUrl.toLocalFile())));

        status = WKFILE_Open(&params, &ndsFileHandle);
        WK_DBG(("QNDSNetworkReplyFileImpl: status [%d]", status));
        if (status != WKFILE_OK) {
            WK_ERROR_DBG(("QNDSNetworkReplyFileImpl: WKFILE_Open failed"));
            QString arg1 = QString(QLatin1String("Error opening %1")).arg(sourceUrl.toLocalFile());
            message = QCoreApplication::translate("QNetworkAccessFileBackend", arg1.toLocal8Bit().data());
            networkError = (status == WKFILE_FILE_NOT_FOUND) ?
                               QNetworkReply::ContentNotFoundError :
                               QNetworkReply::ContentAccessDenied;
        }
    }

    if (WKFILE_OK != status) {
        setError(networkError, message);
        QMetaObject::invokeMethod(this, "error", Qt::QueuedConnection,
            Q_ARG(QNetworkReply::NetworkError, networkError));
        ndsFileHandle = 0;
    } else {
        INVOKE_QUEUED_METHOD("metaDataChanged");
    }

    INVOKE_QUEUED_METHOD("finished");
}

QNDSNetworkReplyFileImpl::~QNDSNetworkReplyFileImpl()
{
    if (ndsFileHandle)
    {
        WKFILE_Close(ndsFileHandle);
        ndsFileHandle = 0;
    }
}

void QNDSNetworkReplyFileImpl::close()
{
    QNetworkReply::close();
    if (ndsFileHandle)
    {
        WKFILE_Close(ndsFileHandle);
        ndsFileHandle = 0;
    }
}

void QNDSNetworkReplyFileImpl::abort()
{
    QNetworkReply::close();
    if (ndsFileHandle)
    {
        WKFILE_Close(ndsFileHandle);
        ndsFileHandle = 0;
    }
}

qint64 QNDSNetworkReplyFileImpl::bytesAvailable() const
{
    WKFILE_STATUS status = WKFILE_ERROR;
    unsigned int availableBytes = 0;
    if (ndsFileHandle)
    {
        status = WKFILE_GetAvailableBytes(ndsFileHandle, &availableBytes);
        if (status != WKFILE_OK)
        {
            qDebug() << "Getting Available Bytes Failed!!";
        }
    }
    return QNetworkReply::bytesAvailable() + availableBytes;
}

qint64 QNDSNetworkReplyFileImpl::size() const
{
    WKFILE_STATUS status = WKFILE_ERROR;
    unsigned int fileSize = 0;
    if (ndsFileHandle)
    {
        status = WKFILE_GetSize(ndsFileHandle, &fileSize);
        if (status != WKFILE_OK)
        {
            qDebug() << "Getting File Size Failed!!";
        }
    }
    return (qint64) fileSize;
}

qint64 QNDSNetworkReplyFileImpl::readData(char *data, qint64 maxlen)
{
    WKFILE_STATUS status = WKFILE_ERROR;
    int read_bytes = -1;
    if (ndsFileHandle)
    {
        status = WKFILE_Read(ndsFileHandle, (unsigned char*) data, maxlen, &read_bytes);
        if (status != WKFILE_OK)
        {
            read_bytes = -1;

        }
    }
    return read_bytes;
}

bool QNDSNetworkReplyFileImpl::isSequential () const
{
    return true;
}

QT_END_NAMESPACE

#include "moc_qndsnetworkreplyfileimpl.cpp"

