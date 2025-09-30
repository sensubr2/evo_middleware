#include "util.h"
#include <QTest>
#include <QDebug>
#include <QProcess>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDataStream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QThread>
#include "cmaf_interface.h"
#include "cmafinstallresponse.h"

// send without args
bool Util::dbus_send (QString service, QString path, QString interface, QString method)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, interface, method);
    bool ok = QDBusConnection::sessionBus().send(message);
    return ok;
}

// send with args
bool Util::dbus_send (QString service, QString path, QString interface, QString method,
                      QList<QVariant> &args)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, interface, method);
    message.setArguments(args);
    bool ok = QDBusConnection::sessionBus().send(message);
    return ok;
}

QString Util::dbus_call_sync (QString service, QString path, QString interface, QString method)
{
    qDebug() << "Util::dbus_call_sync called ";
    QDBusInterface remoteApp(service, path, interface);
    QDBusReply<QString> retString = remoteApp.call(method);

    if ( retString.isValid() ) {
        qDebug() << "retString = " << retString;
    }
    return retString;
}

//To verify if the process is running or not.
bool Util::isProcessRunning(QString process_name)
{
    QString ps_grep = QString("/bin/bash -c \"ps -ef | grep %1 | grep -v grep\"").arg(process_name);
    bool process_is_running = false;
    QProcess process;
    process.start(ps_grep);
    process.waitForFinished(-1);

    QByteArray out = process.readAllStandardOutput();

    if (out.contains(process_name.toUtf8())) {
        process_is_running = true;
    }
    return process_is_running;
}

QString Util::getConfiguredStorageMode(QString cfgFileName) {
    QFile configFile(cfgFileName);
    QString sMode = "";
    if (configFile.open(QIODevice::ReadOnly)) {
        QString configSettings = configFile.readAll();
        configFile.close();
        QJsonParseError err;
        QJsonDocument configDoc = QJsonDocument::fromJson(configSettings.toUtf8(), &err);
        if (err.error == QJsonParseError::NoError) {
            sMode = configDoc.object().toVariantMap().value("storage_mode").toString();
        }
    }
    qDebug() << "storage_mode : '" << sMode << "'";

    return sMode;
}

qlonglong Util:: sizeOffolder(QString path)
{
    qlonglong size = 0;
    QDir folder;
    folder.setPath(path);
    QFileInfoList fileInfoList = folder.entryInfoList(QDir::AllEntries|QDir::NoDotAndDotDot);
    for ( int i = 0; i < fileInfoList.size(); ++i )
    {
        if ( fileInfoList.at(i).isDir() )
        {
            size += fileInfoList.at(i).size();
            size += sizeOffolder(fileInfoList.at(i).absoluteFilePath());
        }
        else
        {
            size += fileInfoList.at(i).size();
        }
    }
    return size;
}

bool Util:: WriteToFile(QString fileName, qlonglong bytesToWrite)
{
    //writing junk data in 5 MB size at a time.
    const int  writeBufferSize              = 1024 * 1024 * 5;
    const char writeBuffer[writeBufferSize] = {0};
    qlonglong  totalBytesWritten            = 0;
    qlonglong  pending                      = 0;
    int        chunk                        = 0;
    QFile      tmpFile(fileName);

    bool status = tmpFile.open(QIODevice::WriteOnly);
    if ( status == true )
    {
        QDataStream tmpFileStream(&tmpFile);
        pending = bytesToWrite;

        while ( pending > 0)
        {
            chunk = pending > writeBufferSize ? writeBufferSize : pending;
            if ( -1 == tmpFileStream.writeRawData(writeBuffer,chunk))
            {
                qDebug()<<"Error writing to in file: "<< fileName;
                break;
            }
            else
            {
                totalBytesWritten += chunk;
            }

            pending -= chunk;
        }

        tmpFile.flush();
        tmpFile.close();
    }

    if ( totalBytesWritten == bytesToWrite )
    {
        status = true;
    }
    else
    {
        status = false;
    }
    return status;
}

bool Util:: uninstall(QStringList appsToUninstall)
{
    bool status = true;
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event;
    for ( int i = 0;i < appsToUninstall.size(); i++ )
    {
        event = packageManager.uninstall(appsToUninstall[i]);
        QThread::sleep(3);
        if (true == event.isValid() )
        {
            CmafInstallResponse resp(event);
            qDebug() << "UnInstall of "<< appsToUninstall[i] <<" status: "<<resp.status();
            if ( "success" != resp.status() )
            {
                status = false;
                // not break from loop, so that all the apps are attempted to uninstall
            }
        }
        else
        {
            qDebug() << "UnInstall of "<< appsToUninstall[i] <<" failed in event response. ";
            status = false;
            // not break from loop, so that all the apps are attempted to uninstall
        }
    }
    return status;
}
