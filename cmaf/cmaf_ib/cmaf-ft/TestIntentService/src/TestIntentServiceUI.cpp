/*
 * Copyright Synamedia, All rights reserved
 */
#include "TestIntentServiceAdaptor.h"
#include "TestIntentServiceUI.h"
#include "stdlib.h"
#include "cmaf.h"
#include "UserInterface.h"

#include <QDebug>
static QString TESTINTENT_SERVICENAME = "com.cisco.test.intentservice";
static QString TESTINTENT_SERVICEPATH = "/com/cisco/test/intentservice";
namespace cmaf
{

TestIntentServiceUI::TestIntentServiceUI()
    : UserInterface(),testIntent(NULL),m_view(NULL)
{
    new TestIntentServiceAdaptor(this);
    QDBusConnection bus = QDBusConnection::sessionBus();
    if(true == bus.registerObject(TESTINTENT_SERVICEPATH, this)) {
        if(false == bus.registerService(TESTINTENT_SERVICENAME)) {
            qCritical() << "DBUS registerService failed";
            QDBusConnection::sessionBus().unregisterObject(TESTINTENT_SERVICEPATH);
        }
    }
    else{
        qCritical() << "DBUS Connection Object creation failed";
    }
    qDebug() << "TestIntentServiceUI::ctor() completed";
}

TestIntentServiceUI::TestIntentServiceUI(const TestIntentServiceUI& other)
    : UserInterface(other)
{
}

TestIntentServiceUI::~TestIntentServiceUI()
{
    qDebug() << "TestIntentServiceUI::dtor() ";
    if (QDBusConnection::sessionBus().unregisterService(TESTINTENT_SERVICENAME))
        qDebug() << "DBus service " << TESTINTENT_SERVICENAME << " unregistration succeeded";
    else {
        qWarning() << "DBus service " << TESTINTENT_SERVICENAME << " unregistration failed";
    }
}

void TestIntentServiceUI::onStart() {
    qDebug() << "TestIntentServiceUI::onStart";
    UserInterface::onStart();
}

void TestIntentServiceUI::onCreate()
{
    qDebug() << "TestIntentServiceUI::onCreate";
    UserInterface::onCreate();
}

void TestIntentServiceUI::onDestroy()
{
    qDebug() << "TestIntentServiceUI::onDestroy";
    UserInterface::onDestroy();
}

void TestIntentServiceUI::onStop() {
    UserInterface::onStop();
}

bool TestIntentServiceUI::StartWithIntent(const QString &action, const QString &type, const QString &data)
{
    qDebug() << "TestIntentServiceUI::StartWithIntent type: " << type << " ; action:" << action << "; data : " << data;
    if (action.isEmpty() || type.isEmpty() || data.isEmpty()) {
        return false;
    }

    testIntent.setAction(action);
    testIntent.setType(type);
    testIntent.setData(data);

    qDebug() << "QmlIntent::startActivity: " << data;

    return startUi(testIntent);
}

void TestIntentServiceUI::onIntentResult(Intent intent, bool success, const QString& data)
{
    Q_UNUSED(intent);
    qDebug() << "TestIntentServiceUI::onIntentResult: " << success << ", reply " << data;
    intentResult = data;
}

QString TestIntentServiceUI::GetIntentResult() {
    qDebug() << "TestIntentServiceUI::GetIntentResult : result is " << intentResult;
    return intentResult;
}
View* TestIntentServiceUI::buildView()
{
    qDebug() <<"TestIntentServiceUI::buildView() called";
    if ( ! getView()) {
        qDebug() << "TestIntentServiceUI::buildView : "<< getUserInterfaceInfo().getCanonicalId();
        m_view = new TestIntentServiceView(getUserInterfaceInfo().getCanonicalId());
    }
    else {
        qDebug() << "EvoJvmUserInterface::buildView : "<< getUserInterfaceInfo().getCanonicalId() << "ALREADY EXISTS";
    }
    return getView();
}

View* TestIntentServiceUI::getView()
{
    qDebug()<<"TestIntentServiceUI::getView called";
    return m_view;
}

} //namespace cmaf

