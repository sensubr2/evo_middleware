/**
 * The Class Util has all the utilities that are required for the application
 * to interact with CMAF.
 */

#ifndef DBUSUTIL_H
#define DBUSUTIL_H
#include <QString>
#include <QStringList>
#include <QDBusConnection>
#include <QDBusMessage>

class Util
{
public:
    static bool isProcessRunning(QString process_name);

    static bool dbus_send(QString service, QString path, QString interface, QString method);
    static bool dbus_send(QString service, QString path, QString interface, QString method,
                          QList<QVariant> &args);
    static QString dbus_call_sync (QString service, QString path, QString interface, QString method);

    static QString getConfiguredStorageMode(QString cfgFileName);
    // returns the size of the 'path' folder including its all sub directory contents.
    static qlonglong sizeOffolder(QString path);
    static bool WriteToFile(QString fileName, qlonglong bytesToWrite);
    static bool uninstall(QStringList appsToUninstall);
};

#endif // DBUSUTIL_H
