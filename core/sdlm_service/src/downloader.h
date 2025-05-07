/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef DOWNLOADER_H
#define DOWNLOADER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QNetworkConfigurationManager>
#include <QTimer>
#include <QSslCertificate>

#define DOWNLOAD_PROGRESS_TIMEOUT  5000 //wait timeout for to check whether download in progress or not
#define SSL_CERTIFICATE "/NDS/ssl/cert.pem"

static const QString METHOD_GET = "GET";
static const QString METHOD_POST = "POST";
static const QString METHOD_PUT = "PUT";

/*
Downloader
==========
This class is introduce to handle the HTTP request for CMAF packages download via IP download mechanism
*/

class Downloader : public QObject
{
    Q_OBJECT
public:
    Downloader(QObject *parent = 0);
    ~Downloader();
    void setSslConfiguration();
    static Downloader* getInstance();
    /**
     * @brief startDownload, initiate the download package for given url and store into given location
     * @param reqURL
     * @param downloadLocation, absolute path to store download package
     */
    Q_INVOKABLE void startDownload(QString reqURL, QString downloadLocation, QString packageId, QString packageVersion);
    /**
     * @brief runtimeDownload, initiate the download package for given url and store into given location
     * @param reqURL
     * @param downloadLocation, absolute path to store download package
     */
    Q_INVOKABLE void runtimeDownload(QString reqURL, QString downloadLocation);
    /**
     * @brief abortDownload, abort the package download
     */
    Q_INVOKABLE void abortDownload();
    /**
     * @brief removeFile, clean the download package
     * @param downloadLocation
     */
    Q_INVOKABLE void removeFile(QString downloadLocation);

    Q_INVOKABLE void requestSwdlService(QString reqURL, QString method="GET", QString data="");

    /**
     * @brief getDeviceOnlineStatus, returns the system online status
     * @return
     */
    bool getDeviceOnlineStatus();

    /**
     * @brief getDownloadStartTime, returns the download start time in UTC
     * @return
     */
    QString getDownloadStartTime();

    /**
     * @brief getDownloadEndTime, returns the download end time in UTC
     * @return
     */
    QString getDownloadEndTime();

    /**
     * @brief getDownloadByteRate, returns download speed
     * @return
     */
    double getDownloadByteRate();

    /**
     * @brief getTotalBytesDownloaded, returns the total bytes downloaded
     * @return
     */
    qint64 getTotalBytesDownloaded();
    /**
     * @brief setDownloadToFlash, sets if file to be downloaded
     *                                  to flash or RAM
     * @param downloadToFlash to use flash set true, else false
     * */
    void setDownloadToFlash(bool downloadToFlash);

signals:
    /**
     * @brief notifyDownloadStatus, notify the download status
     * @param QNetworkReply::NetworkError, netowrk error code
     */
    void notifyDownloadStatus(QNetworkReply::NetworkError reply);
    /**
     * @brief notifyRuntimeDownloadStatus, notify the download status
     * @param QNetworkReply::NetworkError, netowrk error code
     */
    void notifyRuntimeDownloadStatus(QNetworkReply::NetworkError reply);
    /**
     * @brief notifySWDLMgrDownloadStatus, notify the download status
     * @param QNetworkReply::NetworkError, netowrk error code
     */
    void notifySWDLMgrDownloadStatus(QNetworkReply::NetworkError reply, QByteArray responseData);
    /**
     * @brief notifyNetworkConnectionStateChanged, notify the system online status
     * @param isActive
     */
    void notifyNetworkConnectionStateChanged(bool isActive);
    /**
     * @brief notifyDownloadPercentage, notify download percentage
     * @param isActive
     */
    void notifyDownloadPercentage(int percentage);
    /**
     * @brief notifyFlushToDisk, notify to flush data to disk
     * @param fd file handle
     */
    void notifyFlushToDisk(int fd);
    /**
     * @brief restartDownload, starts/restarts download
     * @param acceptRange tells whether 'Range' field to be
     *                    used in HTTP GET request or not
     */
    void restartDownload(bool acceptRange);

public slots:
    /**
     * @brief onDownloadProgress, slot will be invoked by QNetworkReply 'downloadProgress' signal for know
     * the download progress percentage
     * @param bytesRead
     * @param totalBytes
     */
    void onDownloadProgress(qint64 bytesRead, qint64 totalBytes);

    /**
     * @brief onDownloadReadyRead, slot will be invoked by QNetworkReply 'readyRead' signal every time new data is available
     *  for reading from the device and storing data into file
     */
    void onDownloadReadyRead();
    /**
     * @brief onRuntimeDownloadReadyRead, slot will be invoked by QNetworkReply 'readyRead' signal every time new data is available
     *  for reading from the device and storing data into file
     */
    void onRuntimeDownloadReadyRead();

    /**
     * @brief onDownloadReadyRead, slot will be invoked by QNetworkReply 'readyRead' signal every time new data is available
     *  for reading from the device
     */
    void onResponseReadyRead();
    /**
     * @brief onHeaderResponseReadyRead, slot will be invoked by QNetworkReply 'readyRead' signal every time new data is available
     *  for reading from the device and processing its header
     */
    void onHeaderResponseReadyRead();
    /**
     * @brief onDownloadFinished, slot will be invoked by QNetworkReply 'finished' signal, and it is used for
     * to notify download status and clearing required data
     */
    void onDownloadFinished ();
    /**
     * @brief onRuntimeDownloadFinished, slot will be invoked by QNetworkReply 'finished' signal, and it is used for
     * to notify download status and clearing required data
     */
    void onRuntimeDownloadFinished ();
    /**
     * @brief onHeaderRequestFinished, slot will be invoked by QNetworkReply 'finished' signal, and it is used for
     * to notify header response status and clearing required data
     */
    void onHeaderRequestFinished ();
    /**
     * @brief onDownloadFinishedSWDLMgrRequest, slot will be invoked by QNetworkReply 'finished' signal, and it is used for
     * to notify download status and clearing required data. This slot is handle for simple http request and not for download file request
     */
    void onDownloadFinishedSWDLMgrRequest ();
    /**
     * @brief onNetworkConfigurationChanged, slot will be invoked by QNetworkConfigurationManager 'QNetworkConfiguration' signal on network configuration change
     * to get to know device is in online or not
     * @param config
     */
    void onNetworkConfigurationChanged(const QNetworkConfiguration &config);
    /**
     * @brief handleDownloadProgressTimeoutSlot, slot is invoked by m_downloadProgressTimer timeout
     * checks the download is in progress or not, if it in progress notify the notifyDownloadPercentage
     */
    void handleDownloadProgressTimeoutSlot();
    /**
     * @brief handleFlushToDisk, slot is invoked by notifyFlushToDisk(fd) signal
     * calls fsync() on the given file handle fd, if it is valid
     */
    void handleFlushToDisk(int fd);
    void onRestartDownload(bool acceptRange);
private:
   bool isAcceptRangeSupported(QNetworkReply *headerReply);
   bool isTmpFileValid(QNetworkReply *headerReply);
   void resetProgress();
   void resetProgressTimer();
   void resetTmpFile();
   void resetReply();
   void makeDownloadPath(QString &downloadPath);
   QString makeDownloadPath(QString &downloadPath, QString packageId, QString packageVersion);
   void checkNewtworkStatus();
   void cleanupResources();
   QList<QSslError> ignoreSslErrors(const QList<QSslCertificate> &certList);
   QNetworkConfigurationManager m_ntwrkMgr;
   QNetworkAccessManager *manager; //to process HTTP request
   QNetworkReply *m_reply; //to handle the data and meta data related to a request posted with QNetworkAccessManager.
   QString m_reqURL; //contains the URL path
   QString m_downloadedFile; //contains download file path
   QByteArray m_responseData; //response data incase of SWDL requests
   QFile *m_file, *m_runtimeFile;   //contains download file pointer
   bool m_requestActive; //holds the information about whether request[HTTP] handling under process or not
   bool m_isDeviceOnline; //holds the information about device online status
   QTimer m_downloadProgressTimer; //to check package download is in progress or not on timeout
   int m_downloadPercentage; //holds the information about current package download percentage
   int m_prevDownloadPercentage; //holds the information about download percentage after timer timeOut
   QString m_downloadStartTimeUTC;
   QString m_downloadEndTimeUTC;
   double m_downloadByteRate; // Bytes per second
   qint64 m_totalBytesDownloaded;
   QTime m_downloadTime;
   qint64 m_downloadedBytes;
   qulonglong m_remoteFileSize;
   bool m_downloadToFlash;
   QList<QSslError> m_ignoreSslErrors;

};

#endif // DOWNLOADER_H
