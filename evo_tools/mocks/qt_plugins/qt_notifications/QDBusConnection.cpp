#include "QDBusConnection.h"

// Static member definitions
QString QDBusConnection::s_lastObjectPath;
QObject* QDBusConnection::s_lastRegisteredObject = nullptr;
QString QDBusConnection::s_lastServiceName;
QDBusConnection QDBusConnection::s_sessionBusInstance;

QDBusConnection& QDBusConnection::sessionBus()
{
    return s_sessionBusInstance;
}

bool QDBusConnection::registerObject(const QString& path, QObject* object)
{
    s_lastObjectPath = path;
    s_lastRegisteredObject = object;
    return true; // Mock always succeeds
}

bool QDBusConnection::registerService(const QString& serviceName)
{
    s_lastServiceName = serviceName;
    return true; // Mock always succeeds
}

QString QDBusConnection::getLastObjectPath()
{
    return s_lastObjectPath;
}

QObject* QDBusConnection::getLastRegisteredObject()
{
    return s_lastRegisteredObject;
}

QString QDBusConnection::getLastServiceName()
{
    return s_lastServiceName;
}

void QDBusConnection::resetMockState()
{
    s_lastObjectPath.clear();
    s_lastRegisteredObject = nullptr;
    s_lastServiceName.clear();
}