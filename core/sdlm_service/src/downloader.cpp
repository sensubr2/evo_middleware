/*
 * Copyright Synamedia, All rights reserved
 */
/*
*
*  Project Name        :CMAF
*  Task/Module Name    :SDLM_Service
*  File Name           :Downloader.cpp
*  Author              :Prabahar Karnamaharajan
*  Originated          :4/04/2017
*
*  Description         :This file contains functions to handle the download packages
*                       using IP (URL based)
*
******************************************************************************/
#include "downloader.h"
#include "sdlm_if.h"
#include <unistd.h>
#include <dirent.h>
#include <QSslConfiguration>
#include <QProcess>
#include <QDirIterator>

/*TODO: NETWORK BUFFER size shall be configurable*/
#define SWDL_NETWORK_BUFFER_SIZE (2*1024*1024)
#define SWDL_NW_BUFFER_FLUSH_THRESHOLD_SIZE (1*1024*1024)
#define SWDL_TMP_DOWNLOAD_SUBDIR "/tmp"
#define IS_PARTIALLY_DOWNLOADED_FILE (m_downloadedBytes > 0)
#define IS_FRESH_DOWNLOAD_REQUIRED (m_downloadedBytes == 0)

static void printMeminfo()
{
#ifdef _DEBUG
    QProcess p;
    p.start("awk", QStringList() << "/MemAvailable/ { print $2 }" << "/proc/meminfo");
    p.waitForFinished();
    qDebug() << "MemAvailable:" << p.readAllStandardOutput();
    p.close();
#endif
}

Downloader* Downloader::getInstance() {
    qDebug()<<Q_FUNC_INFO;
    static Downloader instance;
    return &instance;
}

Downloader::Downloader(QObject *parent) :
    QObject(parent)
{
    qDebug() << Q_FUNC_INFO;
    manager = new QNetworkAccessManager(this);
    setSslConfiguration();
    m_reply = NULL;
    m_file = NULL;
    m_runtimeFile = NULL;
    m_isDeviceOnline = false;
    m_downloadedBytes = 0;
    m_remoteFileSize = 0;
    m_downloadToFlash = false;
    connect(&m_ntwrkMgr, SIGNAL(configurationChanged(QNetworkConfiguration)),
                        this, SLOT(onNetworkConfigurationChanged(QNetworkConfiguration)));
    checkNewtworkStatus();
}

void Downloader::setSslConfiguration()
{
    qDebug() << Q_FUNC_INFO;

    QList<QSslCertificate> certList;
    QSslConfiguration config = QSslConfiguration::defaultConfiguration();

    certList = QSslCertificate::fromPath(SSL_CERTIFICATE, QSsl::Pem);

    if (config.caCertificates() != certList)
    {
        config.setCaCertificates(certList);
        QSslConfiguration::setDefaultConfiguration(config);
        m_ignoreSslErrors = ignoreSslErrors(certList);
        if (!m_ignoreSslErrors.isEmpty())
        {
            qDebug() << "not empty in setssl config";
        }
    }
}

Downloader::~Downloader()
{
    m_remoteFileSize = 0;
    m_downloadToFlash = false;
    if ( m_requestActive == true )
    {
        m_requestActive = false;

        if ( m_reply )
        {
            m_reply->abort();
        }
    }

    m_downloadedBytes = 0;
    if ( m_file )
    {
        m_file->flush();
        int fd = m_file->handle();
        if(fd != -1)
        {
            if (-1 == fsync(fd))
            {
                qDebug() << "fsync file failed";
                perror("fsync");
            }
        }
        disconnect(this, SIGNAL(notifyFlushToDisk(int)), this, SLOT(handleFlushToDisk(int)));
        m_file->close();
        delete m_file;
        m_file = NULL;
    }

    if ( manager )
    {
        delete manager;
        manager = NULL ;
    }

    if (m_runtimeFile)
    {
        m_runtimeFile->flush();
        m_runtimeFile->close();
        delete m_runtimeFile;
        m_runtimeFile = NULL;
    }
}


void Downloader::makeDownloadPath(QString &downloadPath)
{
    QDir dir(downloadPath);
    if ( !dir.exists() )
    {
        qDebug() << "Creating " << downloadPath << "directory";
        dir.mkpath(downloadPath);
    }
    else
    {
        qDebug() << downloadPath << " already exists";
    }

}


QString Downloader::makeDownloadPath(QString &downloadPath, QString packageId, QString packageVersion)
{
    QString downloadTmpPath = downloadPath + "/" + packageId + "_" + packageVersion;
    QDir dir(downloadTmpPath);
    QString packageDownloadPath = downloadTmpPath;

    if (dir.exists(dir.absolutePath())) {
        // Directory already exists. There could be a partial download.
        qDebug() << "Package download directory exists: " << downloadTmpPath;
    } else {
        // There could be a directory with older version.
        // Assume a powercut scenario, where an ongoing download was interrupted and
        // at the same time package was upgraded in the cloud. If power was restored
        // after sometime, the downloader may resume a different version of the package.
        // Eventhough the signature validation may fail after download, it is un-necessary
        // to resume a different version of the package. As a better solution, We discard
        // the older version and create a fresh download.
        QString subDir;
        QDirIterator it(downloadPath, (QDir::NoDotAndDotDot | QDir::AllDirs));

        qDebug() << "Directories under [" << downloadPath << "]";
        while (it.hasNext()) {
            it.next();
            subDir = it.fileName();
            qDebug() << "Subdir: " << subDir;

            if (subDir.contains(packageId)) {
                qDebug() << "Removing subdir: " << subDir;
                QDir(it.fileInfo().absoluteFilePath()).removeRecursively();
            }
        }

        // Directory doesn't exists.
        // Create a directory with the version to be downloaded.
        dir.mkpath(downloadTmpPath);
    }

    return packageDownloadPath;
}

bool Downloader::isTmpFileValid(QNetworkReply *headerReply)
{
    /*TODO validation criteria to be extended*/
    bool partialFileValid = true;
    qint64 currentFileSize = (m_file)?m_file->size():0;
    if (m_remoteFileSize > 0
        && m_downloadedBytes <= m_remoteFileSize
        && currentFileSize <= m_remoteFileSize)
    {
        qDebug() << "Header processing skipped. tmp file size is valid";
        return partialFileValid;
    }
    const char httpContentLengthKey[] = "Content-Length";
    QByteArray httpContentLenghtKeyBA = QByteArray::fromRawData(httpContentLengthKey, strlen(httpContentLengthKey));
    if(m_remoteFileSize <= 0 && headerReply && true == headerReply->hasRawHeader(httpContentLenghtKeyBA))
    {
        qDebug() << "Downloader: content length = " << headerReply->rawHeader(httpContentLenghtKeyBA);
        m_remoteFileSize = headerReply->rawHeader(QByteArray::fromRawData(httpContentLengthKey, strlen(httpContentLengthKey))).toULongLong(NULL, 10);
        qDebug() << "Downloader: remote File size: " << m_remoteFileSize;
        if(m_remoteFileSize > 0 && currentFileSize > 0)
        {
            qDebug() << "valid local and remote file size : m_remoteFileSize = " << m_remoteFileSize
                            << ": local file size = " << currentFileSize;
            if (currentFileSize > m_remoteFileSize)
            {
                    qDebug() << "Downloaded file is stale or invalid";
                    partialFileValid = false;
            }
        }
        else if (m_remoteFileSize <= 0)
        {
            qDebug() << "Unable to get Content-Length from server";
        }
    }
    else
    {
        qDebug() << "Downloader: unable to get " << httpContentLenghtKeyBA << " from server!";
    }
    return partialFileValid;
}

bool Downloader::isAcceptRangeSupported(QNetworkReply *headerReply)
{
    bool rangeAccepted = false;
    if (headerReply)
    {
        const char httpAcceptRangeKey[] = "Accept-Ranges";
        QString httpAcceptRangeValueBytes = "bytes";
        QByteArray httpAcceptRangeKeyBA = QByteArray::fromRawData(httpAcceptRangeKey, strlen(httpAcceptRangeKey));
        if(headerReply->hasRawHeader(httpAcceptRangeKeyBA) && (headerReply->rawHeader(httpAcceptRangeKeyBA) == httpAcceptRangeValueBytes))
        {
            qDebug() << "Downloader: CDN supports  Accept-Range";
            rangeAccepted = true;
        }
        else
        {
            qDebug() << "Downloader: CDN does not support  Accept-Range";
        }
    }
    else
    {
        qDebug() << "Downloader: HTTP HEAD failed :" << headerReply->error();
    }
    return rangeAccepted;
}
void Downloader::startDownload(QString reqURL , QString downloadLocation, QString packageId, QString packageVersion)
{
    int index;
    QString downloadPath;

    qDebug() << "Downloader startDownload started reqURL "<< reqURL;

    index = downloadLocation.lastIndexOf('/');
    downloadPath = downloadLocation.left(index);
    makeDownloadPath(downloadPath);
    m_downloadedFile = downloadLocation;
    m_reqURL = reqURL;
    qDebug() << "Downloader constructed download_loc: "<< m_downloadedFile;

    if(m_downloadToFlash)
    {
        QString downloadTmpPath = downloadPath + QString(SWDL_TMP_DOWNLOAD_SUBDIR);
        downloadTmpPath = makeDownloadPath(downloadTmpPath, packageId, packageVersion);
        QString filePath(downloadTmpPath + downloadLocation.right(downloadLocation.length() - index));
        qDebug() << "Downloader: creating file in flash: " << filePath;
        m_file = new QFile(filePath);
    }
    else
    {
        qDebug() << "Downloader:Creating file in RAM : " << m_downloadedFile;
        m_file = new QFile(m_downloadedFile);
    }

    if (m_file)
    {
        if ( !m_file->open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Unbuffered))
        {
            qDebug()<<"Downloader startDownload failed to open file";
        }
    }
    else
    {
        cleanupResources();
        return;
    }
    connect(this, SIGNAL(restartDownload(bool)), this, SLOT(onRestartDownload(bool)));
    m_totalBytesDownloaded = m_downloadByteRate = m_downloadPercentage = 0;
    emit restartDownload(false);
    qDebug() << "Downloader startDownload triggered";
}

void Downloader::runtimeDownload(QString reqURL , QString downloadLocation)
{
    int index;
    QString downloadPath;
    QNetworkReply *reply = NULL;

    qDebug() << "Downloader startDownload started reqURL "<< reqURL;

    index = downloadLocation.lastIndexOf('/');
    downloadPath = downloadLocation.left(index);

    QDir dir(downloadPath);
    if ( !dir.exists() )
    {
        qDebug() << "Creating " << downloadPath << "directory";
        dir.mkpath(downloadPath);
    }
    else
    {
        qDebug() << downloadPath << " already exists";
    }

    qDebug() << "Downloader constructed download_loc: "<< downloadLocation;


    m_runtimeFile = new QFile(downloadLocation);
    if ( !m_runtimeFile->open(QIODevice::WriteOnly) )
    {
        qDebug()<<"Downloader startDownload failed to open file";
    }

    QNetworkRequest request = QNetworkRequest(QUrl(reqURL));
    /* Software download to use network at lowest priority */
    request.setPriority(QNetworkRequest::LowPriority);
    reply = manager->get(request);
    if(reply) {
        if (!m_ignoreSslErrors.isEmpty())
        {
            reply->ignoreSslErrors(m_ignoreSslErrors);
        }
    }

    connect(reply, SIGNAL(finished()), this, SLOT(onRuntimeDownloadFinished()));
    connect(reply, SIGNAL(readyRead()), this, SLOT(onRuntimeDownloadReadyRead()));

    qDebug() << "Downloader startDownload ended";
}

void Downloader::removeFile(QString downloadLocation)
{
    bool status = false;
    QFile file (downloadLocation);

    status = file.remove();
    qDebug() << "Downloader removeFile status "<< status << " downloadLocation "<< downloadLocation;
}

void Downloader::requestSwdlService(QString reqURL, QString method, QString data)
{
    qDebug() <<Q_FUNC_INFO <<" uri: " << reqURL;

    m_responseData = "";
    QNetworkRequest request = QNetworkRequest(QUrl(reqURL));
    QNetworkReply *reply;

    if(method.compare(METHOD_PUT) == 0) {
        QByteArray bData(data.toUtf8());
        reply = manager->put(request, bData);
    } else {
        reply = manager->get(request);
    }

    connect(reply, SIGNAL(finished()), this, SLOT(onDownloadFinishedSWDLMgrRequest()));
    connect(reply, SIGNAL(readyRead()), this, SLOT(onResponseReadyRead()));
    qDebug() <<Q_FUNC_INFO << " exited";
}

bool Downloader::getDeviceOnlineStatus()
{
    return m_isDeviceOnline;
}

void Downloader::abortDownload()
{
    if ( m_reply != NULL && m_requestActive == true )
    {
        qDebug() << "Downloader abortDownload cancel current download of file "<< m_downloadedFile;
        qDebug() << "isFinished: " << m_reply->isFinished();
        qDebug() << "isRunning: " << m_reply->isRunning();
        m_reply->abort();
        m_requestActive = false;

    }
    else
    {
        qDebug() << "Downloader abortDownload ignoring as request not active";
    }

}

void Downloader::onRestartDownload(bool acceptRange)
{
    qDebug() << Q_FUNC_INFO;
    qint64 fileSize = (m_file)?( m_file->size()):0;
    if (m_file && !m_reqURL.isEmpty())
    {
        m_downloadedBytes = fileSize;
        QUrl reqUrl(m_reqURL);
        QNetworkRequest request = QNetworkRequest(reqUrl);
        /* Software download to use network at lowest priority */
        request.setPriority(QNetworkRequest::LowPriority);
        if (fileSize > 0 && acceptRange)
        {
            QString httpRangeField("bytes=");
            QByteArray httpHeaderRangeKey("Range");
            QString requestRangeString = httpRangeField + QString::number(static_cast<qlonglong>(fileSize)) + "-";
            request.setRawHeader(httpHeaderRangeKey, requestRangeString.toLatin1());
            qDebug() << "Download Range header :" << request.rawHeader(httpHeaderRangeKey);
        }

        m_reply = (manager)?(manager->get(request)):NULL;
        if(m_reply)
        {
            qDebug() << "Downloader New request";
            m_reply->setReadBufferSize(SWDL_NETWORK_BUFFER_SIZE);

            if(!m_ignoreSslErrors.isEmpty())
            {
                m_reply->ignoreSslErrors(m_ignoreSslErrors);
            }

            m_requestActive = true;
            /* Fresh download from byte 0 */
            if ((acceptRange && IS_PARTIALLY_DOWNLOADED_FILE)
                || (IS_FRESH_DOWNLOAD_REQUIRED))
            {
                qDebug() << "Requesting HTTP GET file";
                connect(this, SIGNAL(notifyFlushToDisk(int)), this, SLOT(handleFlushToDisk(int)));
                connect(m_reply, SIGNAL(finished()), this, SLOT(onDownloadFinished()));
                connect(m_reply, SIGNAL(readyRead()), this, SLOT(onDownloadReadyRead()));
                connect(&m_downloadProgressTimer, SIGNAL(timeout()),
                                            this, SLOT(handleDownloadProgressTimeoutSlot()));
                m_downloadProgressTimer.start(DOWNLOAD_PROGRESS_TIMEOUT);
                m_downloadPercentage = 0;
                m_prevDownloadPercentage = 0;
                m_downloadByteRate = 0;
                connect(m_reply, SIGNAL(downloadProgress(qint64,qint64)),
                        this, SLOT(onDownloadProgress(qint64,qint64)));
                m_downloadTime.start();
                m_downloadStartTimeUTC = QDateTime::currentDateTimeUtc().toString();
                m_downloadEndTimeUTC = "";
            }
            else
            {
                qDebug() << "Requesting HTTP Header info";
                connect(m_reply, SIGNAL(finished()), this, SLOT(onHeaderRequestFinished()));
                connect(m_reply, SIGNAL(readyRead()), this, SLOT(onHeaderResponseReadyRead()));
            }
        }
        else
        {
            qDebug() << "HTTP GET request failed!!";
        }
    }
    else
    {
        qDebug() << "m_file is not created yet!! OR m_reqURL = " << m_reqURL;
    }
}
void Downloader::onHeaderResponseReadyRead()
{
    qDebug() << Q_FUNC_INFO;
    QNetworkReply *reply = (QNetworkReply *)sender();
    if ( reply && (reply->error() == QNetworkReply::NoError) && m_file)
    {
        reply->abort();
    }
    else if (reply && reply->error() != QNetworkReply::NoError)
    {
        qDebug() << "onHeaderResponseReadyRead: " << reply->error();
    }
    else if (!m_file)
    {
        qDebug() << "onHeaderResponseReadyRead: m_file is ivalid";
    }
    else
    {
        qDebug() << "onHeaderResponseReadyRead FAILED";
    }
}
void Downloader::onHeaderRequestFinished()
{
    qDebug() << Q_FUNC_INFO;
    bool acceptRange = false;
    bool restartRequired = false;
    QNetworkReply *reply = (QNetworkReply *)sender();
    if (m_reply && reply)
    {
        /* On first chunk reception,
         * 1. verify if 'Range' field is supported
         *      if 'Accept-Range' is supported,
         *      start fresh download for remaining file data
         * 2. verify the file size is valid
         *      if file size exceeds remote file size,
         *      discard the downloaded file and create new
         * 3.   start fresh download
         * */
        QNetworkReply::NetworkError error =  reply->error();
        qDebug() << "onHeaderRequestFinished: error:" << error;
        QUrl reqUrl(reply->request().url());
        if (error == QNetworkReply::OperationCanceledError)
        {
            acceptRange = isAcceptRangeSupported(reply);
            qDebug() << "Range field insertion in HTTP header:" << acceptRange;

            if (!acceptRange
                    || (m_file && !isTmpFileValid(reply)))
            {
                qDebug() << "acceptRange is not supported or Tmp File invalid. Removing it";
                /* remove the file (implicitly closed) */
                m_file->remove();
            }
            m_downloadedBytes = m_file->size();
            qDebug() << "m_downloadedBytes = " << m_downloadedBytes;
            if (m_file && !m_file->isOpen())
            {
                QString tmpFileName = (QFileInfo(*m_file)).absoluteFilePath();
                resetTmpFile();
                if (!tmpFileName.isEmpty())
                {
                    qDebug() << "New Tmp file Object is created and opened";
                    if (NULL != (m_file = new QFile(tmpFileName)))
                    {
                        if (!m_file->open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Unbuffered))
                        {
                            qDebug() << "m_file open failed";
                        }
                    }
                }
            }
            else
            {
                qDebug() << "Error: Skipping file open";
            }
            /* if server supports Accept-Range, retrigger download with Range header */
            qDebug() << "restarting Download..";
            /* HTTP headers and downloaded files are validated */
            /* Actual Download of File can start */
            restartRequired = true;
        }
        else
        {
            qDebug() << "Unhandled network error in header request: FAILING DOWNLOAD." << error;
            notifyDownloadStatus(error);
        }
        disconnect(m_reply, SIGNAL(finished()), this, SLOT(onHeaderRequestFinished()));
        disconnect(m_reply, SIGNAL(readyRead()), this, SLOT(onHeaderResponseReadyRead()));
        m_reply->deleteLater();
        m_reply = NULL;
        if (restartRequired)
        {
            emit restartDownload(acceptRange);
        }
    }
    else
    {
        qDebug() << "Error:Invalid reply";
    }

}

void Downloader::onDownloadReadyRead ()
{
    QNetworkReply *reply = (QNetworkReply *)sender();
    if ( reply && (reply->error() == QNetworkReply::NoError) && m_file)
    {
#ifdef _DEBUG
        qDebug() << "onDownloadReadyRead: HEADERS:\n" << reply->rawHeaderPairs();
#endif
        if(SWDL_NW_BUFFER_FLUSH_THRESHOLD_SIZE <= reply->bytesAvailable())
        {
            m_file->write(m_reply->readAll());
#ifdef SDLM_DYNAMIC_BITRATE_SUPPORT
            /* Based on the bit rate of download, change the network buffer size */
            if (m_reply && m_reply->isRunning() && m_downloadByteRate > 0)
            {
                qDebug() << "Setting Read Buffer size = " << m_downloadByteRate;
                m_reply->setReadBufferSize(m_downloadByteRate);
            }
#endif
            if (m_downloadToFlash)
            {
                printMeminfo();
                m_file->flush();
                /* QFile::flush() flushes the data only to system buffer */
                /* For flushing to disk, fsync() is needed */
                int fd = m_file->handle();
                emit notifyFlushToDisk(fd);
                printMeminfo();
            }
            else
            {
                qDebug() << "Downloading to RAM";
            }
            qDebug() << "onDownloadReadyRead: file size = " << m_file->size();
        }
    }
    else
    {
        qDebug() << "onDownloadReadyRead: error";
    }
}
void Downloader::onRuntimeDownloadReadyRead ()
{
    QNetworkReply *reply = (QNetworkReply *)sender();
    if ( m_runtimeFile )
    {
        m_runtimeFile->write(reply->readAll());
    }
}

void Downloader::onResponseReadyRead()
{
    QNetworkReply *reply = (QNetworkReply *)sender();
    m_responseData.append(reply->readAll());
    qDebug() << Q_FUNC_INFO <<"Response Data: "<< m_responseData;
}

void Downloader::onDownloadFinished()
{
    qDebug() << Q_FUNC_INFO;

    QString originPath("");
    /* Write the last chunk to file */
    if(m_file)
    {
        m_downloadedBytes = 0;
        if (m_reply && m_reply->bytesAvailable() > 0)
        {
            m_file->write(m_reply->readAll());
            m_remoteFileSize = 0;
            if (m_downloadToFlash)
            {
                int fd = m_file->handle();
                if (fd != -1)
                {
                    if (-1 == fsync(fd))
                    {
                        qDebug() << "fsync file failed";
                        perror("fsync");
                    }
                }
            }
        }
        originPath = (QFileInfo(*m_file)).absoluteFilePath();
    }

    if ( m_requestActive == true )
    {
        m_requestActive = false;
        QNetworkReply::NetworkError error = m_reply->error();
        qDebug() << Q_FUNC_INFO << " with error: " << m_reply->errorString();
        cleanupResources();
        /* If finished with no network errors,
         * Move the downloaded file to final location*/
        if ((m_downloadToFlash)
            && (!originPath.isEmpty())
            && (error == QNetworkReply::NoError))
        {
            qDebug() << "Downloader: Moving path :" << originPath << " to " << m_downloadedFile;
            QDir dir;
            dir.setPath("/");
            qDebug() << "Downloader: rename status: " << dir.rename(originPath, m_downloadedFile);
            QFile *destFile = new QFile(m_downloadedFile);
            if (destFile)
            {
                if ( !destFile->open(QIODevice::ReadOnly))
                {
                    qDebug() << "Unable to open destFile";
                }
                int fd = destFile->handle();
                if (fd != -1 )
                {
                    if (-1 == fsync(fd))
                    {
                        qDebug() << "fsync file failed";
                        perror("fsync");
                    }
                    /* Calling fsync() does not necessarily ensure
                     * that the entry in the directory containing
                     * the file has also reached disk. For that
                     * an explicit fsync() on a file descriptor for
                     * the directory is also needed
                     * */
                    QString destDirPath = QFileInfo(*destFile).absolutePath();
                    DIR *dir = opendir(destDirPath.toUtf8().constData());
                    if (dir)
                    {
                        int dd = dirfd(dir);
                        if (dd != -1)
                        {
                            if (-1 == fsync(dd))
                            {
                                qDebug() << "fsync dir failed";
                                perror("fsync");
                            }
                        }
                        else
                        {
                            qDebug() << "Unable to fsync dir";
                        }
                        closedir(dir);
                        dir = NULL;
                    }
                    else
                    {
                        qDebug() << "Unable to open dir" << destDirPath;
                    }
                }
                else
                {
                    qDebug() << "Unable to fsync file";
                }
                destFile->close();
                delete destFile;
                destFile = NULL;
            }

            int index=originPath.lastIndexOf('/');
            QString downloadPath = originPath.left(index);
            QDir downloadDir(downloadPath);

            if((downloadDir.exists(downloadDir.absolutePath())))
            {
                qDebug() << "Cleaning up the tmp download directory: "<< downloadPath;
                downloadDir.rmdir(downloadDir.absolutePath());
            }
        }
        emit notifyDownloadStatus(error);
        m_downloadEndTimeUTC = QDateTime::currentDateTimeUtc().toString();
    }
    disconnect(this, SIGNAL(restartDownload(bool)), this, SLOT(onRestartDownload(bool)));
}

void Downloader::onRuntimeDownloadFinished()
{
    qDebug() << Q_FUNC_INFO;
    QNetworkReply *reply = (QNetworkReply *)sender();
    QNetworkReply::NetworkError error = reply->error();
    qDebug() << Q_FUNC_INFO << " with error: " << reply->errorString();
    disconnect(reply, SIGNAL(finished()), this, SLOT(onRuntimeDownloadFinished()));
    disconnect(reply, SIGNAL(readyRead()), this, SLOT(onRuntimeDownloadReadyRead()));
    reply->deleteLater();
    if (m_runtimeFile)
    {
        m_runtimeFile->flush();
        m_runtimeFile->close();
        delete m_runtimeFile;
        m_runtimeFile = NULL;
    }
    emit notifyRuntimeDownloadStatus(error);
}

void Downloader::onDownloadFinishedSWDLMgrRequest()
{
    qDebug() << Q_FUNC_INFO;
    QNetworkReply *reply = (QNetworkReply *)sender();
    QNetworkReply::NetworkError error = reply->error();
    qDebug() << Q_FUNC_INFO <<" with error: "<<reply->errorString();
    disconnect(reply, SIGNAL(finished()), this, SLOT(onDownloadFinishedSWDLMgrRequest()));
    disconnect(reply, SIGNAL(readyRead()), this, SLOT(onResponseReadyRead()));
    reply->deleteLater();
    emit notifySWDLMgrDownloadStatus(error, m_responseData);
}

void Downloader::onDownloadProgress(qint64 bytesRead, qint64 totalBytes)
{
    int percent = 0;
    m_totalBytesDownloaded = totalBytes+= m_downloadedBytes;

    if(m_downloadByteRate == 0){
        m_downloadByteRate = bytesRead / m_downloadTime.elapsed();
    } else {
        double speed = bytesRead / m_downloadTime.elapsed();
        m_downloadByteRate = (( m_downloadByteRate + speed ) / 2); //calculating average
    }

    if ( totalBytes != 0 && bytesRead != 0)
    {
        bytesRead += m_downloadedBytes;
        /*Include the size of partially downloaded file in percent calculation*/
        percent = ((bytesRead* 100) / (totalBytes));
    }
    m_downloadPercentage = percent;
    qDebug()<< Q_FUNC_INFO <<" bytesRead: "<< bytesRead<<" totalBytes: "<<totalBytes<<" percent: "<<percent;
}

void Downloader::onNetworkConfigurationChanged(const QNetworkConfiguration &config)
{
    qDebug()<< Q_FUNC_INFO <<"configuration changed for network: "<<config.bearerTypeName();
    checkNewtworkStatus();
    emit notifyNetworkConnectionStateChanged(m_isDeviceOnline);
}

void Downloader::handleDownloadProgressTimeoutSlot()
{
    if(m_prevDownloadPercentage != m_downloadPercentage)
    {
        m_prevDownloadPercentage = m_downloadPercentage;
        //notify download progress percentage
        emit notifyDownloadPercentage(m_downloadPercentage);
    }
    else
    {
        qDebug() << "download progress not happening may be connection lost or low bandwidth";
    }
}

void Downloader::checkNewtworkStatus()
{
    bool isDeviceOnline = false;
    QList<QNetworkConfiguration> activeConfigs = m_ntwrkMgr.allConfigurations(QNetworkConfiguration::Active);
    qDebug()<< __FUNCTION__ << "active configs: "<<activeConfigs.count();
    foreach(QNetworkConfiguration config, activeConfigs) {
        if (config.bearerType() == QNetworkConfiguration::BearerEthernet
                || config.bearerType() == QNetworkConfiguration::BearerWLAN)
        {
            isDeviceOnline = true;
            break;
        }
    }
    m_isDeviceOnline = isDeviceOnline;
    qDebug() << __FUNCTION__ << "is Device online: "<<m_isDeviceOnline;
}
void Downloader::handleFlushToDisk(int fd)
{
    qDebug() << Q_FUNC_INFO;
    if (fd != -1)
    {
        if (-1 == fsync(fd))
        {
            qDebug() << "fsync file failed";
            perror("fsync");
        }
    }
}
void Downloader::resetProgress()
{
    qDebug() << Q_FUNC_INFO;
    if  (m_reply)
    {
        m_totalBytesDownloaded = m_downloadByteRate = m_downloadPercentage = 0;
        disconnect(m_reply, SIGNAL(downloadProgress(qint64,qint64)),
                this, SLOT(onDownloadProgress(qint64,qint64)));
    }
}
void Downloader::resetReply()
{
    qDebug() << Q_FUNC_INFO;
    if (m_reply)
    {
        disconnect(m_reply, SIGNAL(finished()), this, SLOT(onDownloadFinished()));
        disconnect(m_reply, SIGNAL(readyRead()), this, SLOT(onDownloadReadyRead()));

        m_reply->deleteLater();
        m_reply = NULL;
    }
}
void Downloader::resetTmpFile()
{
    qDebug() << Q_FUNC_INFO;
    if ( m_file )
    {
        m_file->flush();
        int fd = m_file->handle();
        if (fd != -1)
        {
            if (-1 == fsync(fd))
            {
                qDebug() << "fsync file failed";
                perror("fsync");
            }
        }
        disconnect(this, SIGNAL(notifyFlushToDisk(int)), this, SLOT(handleFlushToDisk(int)));
        m_file->close();
        delete m_file;
        m_file = NULL;
    }
}
void Downloader::resetProgressTimer()
{
    qDebug() << Q_FUNC_INFO;
    /* Stop download Progress timer*/
    if(m_downloadProgressTimer.isActive())
    {
        m_downloadProgressTimer.stop();
    }
    disconnect(&m_downloadProgressTimer, SIGNAL(timeout()),
            this, SLOT(handleDownloadProgressTimeoutSlot()));
}
void Downloader::cleanupResources()
{
    qDebug() << Q_FUNC_INFO;
    resetProgressTimer();
    resetProgress();
    resetReply();
    resetTmpFile();
}

QList<QSslError> Downloader::ignoreSslErrors(const QList<QSslCertificate>& certList) {
    QList<QSslError> ignoreErrors;

    foreach (QSslCertificate certificate, certList) {
        if(certificate.isSelfSigned()) {
            ignoreErrors.append(QSslError(QSslError::HostNameMismatch, certificate));
        }
    }
    return ignoreErrors;
}
void Downloader::setDownloadToFlash(bool downloadToFlash)
{
    m_downloadToFlash = downloadToFlash;
}
QString Downloader::getDownloadStartTime() {
    return m_downloadStartTimeUTC;
}

QString Downloader::getDownloadEndTime() {
    return m_downloadEndTimeUTC;
}

double Downloader::getDownloadByteRate() {
    return m_downloadByteRate;
}

qint64 Downloader::getTotalBytesDownloaded() {
    return m_totalBytesDownloaded;
}
