#include <QTest>
#include "util.h"
#include "cmaf_interface.h"
#include "cmaf_intent.h"
#include "testevojvmapp.h"
#include <QThread>
#include <QDebug>
#include <QDBusInterface>
#include <QDBusPendingCall>
#include <QJsonObject>
#include <QJsonDocument>

static const QString JVM_LAUNCH_FAIL = "NOT_OK";

//tests if CMAF is running and impliments the tests if its running else not.
void TestEvoJvmApp::initTestCase()
{
    QVERIFY(true == Util::isProcessRunning("cmaf_app"));

    QVERIFY(true == TestEvoJvmUtil::checkAndStartPackage("TestIntentService/TestIntentService"));
    QThread::sleep(10);
}

//test to launch an application using the EvoJvm container via intent
void TestEvoJvmApp::testEvoJvmIntentTest()
{
    CMAFIntent cmafIntent;

    QVERIFY(true == cmafIntent.startWithIntent("http://www.cisco.com/launchevojavaapp", "text/uri-list",
                                         "{\"mime-type\":\"application/vss-ibjava\",\"uri\":\"linuxfs:/NDS/cmaf/packages/TestFDR/MoveGraphic.fdr\"}")
            );
    qDebug() << "called start with intent.. starting timer for 10 sec at :" << QTime::currentTime();
    QThread::sleep(10);
    qDebug() << "10 sec timer expired at :" << QTime::currentTime();
    QVERIFY(true == Util::isProcessRunning("evojvmcontainer"));

    qDebug() << "isProcessRunning called . starting timer for 15 sec at :" << QTime::currentTime();

    qDebug() << "5 sec timer expired at :" << QTime::currentTime();

    QVERIFY(JVM_LAUNCH_FAIL != cmafIntent.getIntentResult());

    qDebug()<<"sending keypress event to appproxymanager";
    QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
    interface.asyncCall("keyPressEvent",Qt::Key_Back ,QString() ,false , 1);
    QThread::sleep(15);
}

//test to launch an application using the EvoJvm container via intent
void TestEvoJvmApp::testEvoJvmIntentRestartTest()
{
    CMAFIntent cmafIntent;

    QVERIFY(true == cmafIntent.startWithIntent("http://www.cisco.com/launchevojavaapp", "text/uri-list",
                                         "{\"mime-type\":\"application/vss-ibjava\",\"uri\":\"linuxfs:/NDS/cmaf/packages/TestFDR/HelloWorld.fdr\"}")
            );
    qDebug() << "called start with intent.. starting timer for 10 sec at :" << QTime::currentTime();
    QThread::sleep(10);
    qDebug() << "10 sec timer expired at :" << QTime::currentTime();
    QVERIFY(true == Util::isProcessRunning("evojvmcontainer"));

    qDebug() << "isProcessRunning called . starting timer for 15 sec at :" << QTime::currentTime();

    qDebug() << "5 sec timer expired at :" << QTime::currentTime();

    QVERIFY(JVM_LAUNCH_FAIL != cmafIntent.getIntentResult());

    qDebug()<<"sending keypress event to appproxymanager";
    QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
    interface.asyncCall("keyPressEvent",Qt::Key_Back ,QString() ,false , 1);
    QThread::sleep(15);
}

void TestEvoJvmApp::testEvoJvmInvalidIntentTest()
{
    CMAFIntent cmafIntent;
    QVERIFY(true == cmafIntent.startWithIntent("http://www.cisco.com/launchevojavaapp", "text/uri-list",
                                         "{\"mime-type\":\"application/vss-ibjava\",\"uri\":\"linuxfs:/NDS/cmaf/NoSuchFDR.fdr\"}")
            );

    qDebug() << "called start with intent.. starting timer for 10 sec at :" << QTime::currentTime();
    QThread::msleep(10000);
    qDebug() << "10 sec timer expired at :" << QTime::currentTime();
    QVERIFY(true == Util::isProcessRunning("evojvmcontainer"));

    qDebug() << "isProcessRunning called . starting timer for 15 sec at :" << QTime::currentTime();

    QThread::msleep(5000);
    qDebug() << "5 sec timer expired at :" << QTime::currentTime();

    QString result = TestEvoJvmUtil::parseIntentResponse( cmafIntent.getIntentResult() );

    QVERIFY(JVM_LAUNCH_FAIL == result);
}

void TestEvoJvmApp::testEvoJvmInvalidFDRTest()
{
    CMAFIntent cmafIntent;
    QVERIFY(true == cmafIntent.startWithIntent("http://www.cisco.com/launchevojavaapp", "text/uri-list",
                                         "{\"mime-type\":\"application/vss-ibjava\",\"uri\":\"linuxfs:/NDS/cmaf/invalid.fdr\"}")
            );

    qDebug() << "called start with intent.. starting timer for 10 sec at :" << QTime::currentTime();
    QThread::msleep(10000);
    qDebug() << "10 sec timer expired at :" << QTime::currentTime();
    QVERIFY(true == Util::isProcessRunning("evojvmcontainer"));

    qDebug() << "isProcessRunning called . starting timer for 15 sec at :" << QTime::currentTime();

    QThread::msleep(5000);
    qDebug() << "5 sec timer expired at :" << QTime::currentTime();

    QString result = TestEvoJvmUtil::parseIntentResponse( cmafIntent.getIntentResult() );

    QVERIFY(JVM_LAUNCH_FAIL == result);
}

void TestEvoJvmApp::cleanupTestCase()
{
    QVERIFY(true == TestEvoJvmUtil::checkAndDestroyPackage("TestIntentService/TestIntentService"));
    QThread::sleep(10);
}

/***************  [ TEST_EVO_JVM_UTIL ]  ***************/

bool TestEvoJvmUtil::checkAndStartPackage(const QString& canId)
{
    CMAFInterface cmafInterface(CMAFInterface::AppProxyManager);
    bool ret = false;

    QString procName = canId.split('/').at(0);
    if(!cmafInterface.isValid()) {
        return false;
    }

    if (false == Util::isProcessRunning(procName)){
        if(true == cmafInterface.start(canId)) {
            QThread::sleep(5);
            if(true ==  Util::isProcessRunning(procName)) {
                qDebug() << "checkAndStartPackage : isProcessRunning for \""<< procName << "\" returned true ";
                ret = true;
            }
        }
        else {
            qDebug() << "start of " << canId << " failed";
        }
    }
    else {
        ret = true;
    }

    return ret;
}

bool TestEvoJvmUtil::checkAndDestroyPackage(const QString& canId)
{
    CMAFInterface cmafInterface(CMAFInterface::AppProxyManager);
    bool ret = false;

    QString procName = canId.split('/').at(0);
    if(!cmafInterface.isValid()) {
        return false;
    }

    if(true == Util::isProcessRunning(procName)) {
        QThread::sleep(10);
        if (true == cmafInterface.destroy(canId)) {
            QThread::sleep(5);
            if(false ==  Util::isProcessRunning(canId)) {
                qDebug() << "checkAndDestroyPackage : isProcessRunning for \""<< canId << "\" returned false ";
                ret = true;
            }
        }
        else {
            qDebug() << "destroy of " << canId << " failed";
        }
    }
    else {
        ret = true;
    }

    return ret;
}

QString TestEvoJvmUtil::parseIntentResponse( const QString &jsonString) {
    QJsonDocument resultJDoc = QJsonDocument::fromJson( jsonString.toUtf8() );
    QString result = NULL;

    if( !resultJDoc.isNull() && resultJDoc.isObject() )
    {
        result = resultJDoc.object().find("status").value().toString();
    }

    return result;
}
