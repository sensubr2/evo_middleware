#include <QCoreApplication>
#include "SSAction.h"
#include <stdint.h>

SSAction::SSAction()
{
}

void SSAction::registerPluginTypes()
{
    qDebug() << "registerPluginTypes!!";
    qmlRegisterSingletonType<SSAction>("com.cmaf.bluetooth.remote", 1, 0, "SSAction", &SSAction::qmlInstance);
}

void SSAction::updateSettings()
{
}
