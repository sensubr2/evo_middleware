#include "qndsresourcemanager.h"
#include "qnetworkrequest.h"
#include "qndsnetworkreplyfileimpl.h"
#include "browserconfig.h"
#include "browserapplication.h"
#include "EvoDsmccNetworkReply.h"
#include "EvoUtils.h"

QT_BEGIN_NAMESPACE

QNDSResourceManager::QNDSResourceManager(QObject *resourceManagerParent)
    : QNetworkAccessManager(resourceManagerParent)
{

}

QNDSResourceManager::~QNDSResourceManager()
{

}

QNetworkReply *QNDSResourceManager::createRequest(Operation op, const QNetworkRequest &request,
                                         QIODevice *outgoingData)
{
    QString urlString = request.url().toString();

    if (!BrowserConfig::shared().isUrlAllowedToAccess(request.url())) {
        return new EvoWhitelistNetworkReply(this, request);
    }

    if (request.url().isLocalFile() && !BrowserConfig::shared().isFileAllowedForDirectAccess(request.url())) {
        //TODO: currently all the file requests are directed to QNDSNetworkReplyFileImpl,
        // and we need a handle PUT and DELETE requests in there
        return new QNDSNetworkReplyFileImpl(this, request, op);

    } else if ((urlString.startsWith(QLatin1String(DVB_LOWER_CASE_IDENTIFIER))    ||
                urlString.startsWith(QLatin1String(DSMCC_LOWER_CASE_IDENTIFIER)))) {
        return new EvoDsmccNetworkReply(this, request, op);

    } else {
        return QNetworkAccessManager::createRequest(op, request, outgoingData);

    }
}

EvoWhitelistNetworkReply::EvoWhitelistNetworkReply(QObject *whitelistHandlerParent, const QNetworkRequest &nwRequest)
                                : QNetworkReply(whitelistHandlerParent)
{
    QString errorMessage = QCoreApplication::translate(
        "QNetworkAccessFileBackend", "Access Not Permitted for Url %1").arg(nwRequest.url().toString());
    setUrl(nwRequest.url());
    setFinished(true);
    setError(QNetworkReply::ContentOperationNotPermittedError, errorMessage);
    QMetaObject::invokeMethod(this, "error", Qt::QueuedConnection,
        Q_ARG(QNetworkReply::NetworkError, QNetworkReply::ContentOperationNotPermittedError));
    QMetaObject::invokeMethod(this, "finished", Qt::QueuedConnection);
}

EvoWhitelistNetworkReply::~EvoWhitelistNetworkReply()
{
}

QT_END_NAMESPACE


#include "moc_qndsresourcemanager.cpp"
