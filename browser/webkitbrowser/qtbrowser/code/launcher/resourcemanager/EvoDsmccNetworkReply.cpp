/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  WK Browser
*  Task/Module Name    :  WK DSMCC/DVB
*  File Name           :  EvoDsmccNetworkReply.c
*  Author              :  jagadeeswarar
*
*  Description         :  used for DSMCC/DVB operations
*
******************************************************************************/

#include "QtCore/qdatetime.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QFileInfo>
#include <QMap>
#include "EvoDsmccNetworkReply.h"
#include "EvoUtils.h"
#include "wkmemory.h"
#include "wkdebug.h"

QT_BEGIN_NAMESPACE

#define WK_DBG(x) WK_DSMCC_DEBUG(x)

static QMap <QString, QString>& evoExtensionMap() 
{
    static QMap <QString, QString> extensionMap;

    if (extensionMap.isEmpty()) {
        extensionMap.insert(QLatin1String("css"), QLatin1String("text/css"));
        extensionMap.insert(QLatin1String("json"), QLatin1String("application/json"));
        extensionMap.insert(QLatin1String("gif"), QLatin1String("image/gif"));
        extensionMap.insert(QLatin1String("html"), QLatin1String("text/html"));
        extensionMap.insert(QLatin1String("htm"), QLatin1String("text/html"));
        extensionMap.insert(QLatin1String("ico"), QLatin1String("image/x-icon"));
        extensionMap.insert(QLatin1String("jpeg"), QLatin1String("image/jpeg"));
        extensionMap.insert(QLatin1String("jpg"), QLatin1String("image/jpeg"));
        extensionMap.insert(QLatin1String("js"), QLatin1String("application/x-javascript"));
        extensionMap.insert(QLatin1String("pgm"), QLatin1String("image/x-portable-graymap"));
        extensionMap.insert(QLatin1String("png"), QLatin1String("image/png"));
        extensionMap.insert(QLatin1String("xml"), QLatin1String("text/xml"));
        extensionMap.insert(QLatin1String("xhtml"), QLatin1String("application/xhtml+xml"));
    }
    return extensionMap;
}


EvoDsmccNetworkReply::EvoDsmccNetworkReply(QObject *dsmccHandlerParent, const QNetworkRequest &req, const QNetworkAccessManager::Operation op)
    : QNetworkReply(dsmccHandlerParent)
    , m_fileHandle(0)
{
    setRequest(req);
    setUrl(req.url());
    setOperation(op);
    setFinished(true);
    QNetworkReply::open(QIODevice::ReadOnly);
    WKFILE_OPEN_PARAMS params;
    QByteArray cFileName = req.url().toString().toUtf8();
    params.fileName = cFileName.constData();
    params.openMode = WKFILE_MODE_RD;
    params.fileSize = 0;
    //Pass callback to be notified after object is acquired
    params.callBack = notifyObjectAcquired;
    params.data = this;
    WKFILE_STATUS status = WKFILE_Open(&params, &m_fileHandle);
    
    if (status != WKFILE_OK) {
        QString msg = QCoreApplication::translate("QNetworkAccessFileBackend", "Error opening %1").arg(req.url().path());
        if (status == WKFILE_FILE_NOT_FOUND) {
            setError(QNetworkReply::ContentNotFoundError, msg);
            QMetaObject::invokeMethod(this, "error", Qt::QueuedConnection,
            Q_ARG(QNetworkReply::NetworkError, QNetworkReply::ContentNotFoundError));
        } else {
            setError(QNetworkReply::ContentAccessDenied, msg);
            QMetaObject::invokeMethod(this, "error", Qt::QueuedConnection,
            Q_ARG(QNetworkReply::NetworkError, QNetworkReply::ContentAccessDenied));
        }
        WK_DBG(("File open Failed. Status [%d]", status));
        QMetaObject::invokeMethod(this, "finished", Qt::QueuedConnection);
        m_fileHandle = 0;
    } else {
        QMetaObject::invokeMethod(this, "metaDataChanged", Qt::QueuedConnection);
        
    }
}


EvoDsmccNetworkReply::~EvoDsmccNetworkReply()
{
    if (m_fileHandle) {
        WKFILE_Close(m_fileHandle);
        m_fileHandle = 0;
    }
}

void EvoDsmccNetworkReply::close()
{
    QNetworkReply::close();
    if (m_fileHandle) {
        WKFILE_Close(m_fileHandle);
        m_fileHandle = 0;
    }
}

void EvoDsmccNetworkReply::abort()
{
    QNetworkReply::close();
    if (m_fileHandle) {
        WKFILE_Close(m_fileHandle);
        m_fileHandle = 0;
    }
}

qint64 EvoDsmccNetworkReply::bytesAvailable() const
{
    unsigned int availableBytes = 0;
    if (m_fileHandle) {
        WKFILE_STATUS status = WKFILE_GetAvailableBytes(m_fileHandle, &availableBytes);
        if (status != WKFILE_OK) {
            WK_DBG(("Getting Available Bytes Failed. Status [%d]", status));
        }
    }
    /* Subclasses that reimplement this function must call the base implementation in order to 
       include the size of QIODevices' buffer. so base QNetworkReply::bytesAvailable() also is called.
    */
    return QNetworkReply::bytesAvailable() + availableBytes;
}

qint64 EvoDsmccNetworkReply::size() const
{
    unsigned int fileSize = 0;
    if (m_fileHandle) {
        WKFILE_STATUS status = WKFILE_GetSize(m_fileHandle, &fileSize);
        if (status != WKFILE_OK) {
            WK_DBG(("Getting File Size Failed. Status [%d]", status));
        }
    }
    return fileSize;
}

qint64 EvoDsmccNetworkReply::readData(char *data, qint64 maxlen)
{
    int readBytes = 0;

    if (m_fileHandle) {
        WKFILE_STATUS status = WKFILE_Read(m_fileHandle, reinterpret_cast<unsigned char*>(data), maxlen, &readBytes);

        if (status != WKFILE_OK) {
            //Since status is still not yet redy, return zero. 
            readBytes = 0;
            WK_DBG(("File Read Failed. Status [%d]", status));
            
        }
    }
    return readBytes;
}

bool EvoDsmccNetworkReply::isSequential() const
{
    return true;
} 

void EvoDsmccNetworkReply::notifyObjectAcquired(void* data, WKFILE_STATUS status)
{
    EvoDsmccNetworkReply* dsmccObj = static_cast<EvoDsmccNetworkReply*>(data);
    
    if (status == WKFILE_OK) {
        QString extension = QFileInfo(dsmccObj->url().toString()).suffix();
        const QMap <QString, QString> extensionMap = evoExtensionMap();
            
        //To set mimetype explicitly as sniff algorithm in Qt returns "text/plain" for UTF-8 encoded html pages
        if (extensionMap.contains(extension)) {
            dsmccObj->setHeader(QNetworkRequest::ContentTypeHeader, QVariant(extensionMap.value(extension)));
        }
        emit dsmccObj->readyRead();
    } else {
        emit dsmccObj->error(QNetworkReply::ContentNotFoundError);
    }
    emit dsmccObj->finished();
}

QT_END_NAMESPACE

#include "moc_EvoDsmccNetworkReply.cpp"

