#include <QTest>
#include <QThread>
#include "testqmlapp.h"
#include "util.h"
#include "cmaf_interface.h"

//tests if CMAF is running and impliments the tests if its running else not.
void TestQmlApp::initTestCase()
{
    QVERIFY(true == Util::isProcessRunning("cmaf_app"));
}

//tests the qml application is launched.
void TestQmlApp::testValidQmlAppStart()
{
    bool ret;

    // CMAFInterface to appManager
    CMAFInterface appManager(CMAFInterface::AppProxyManager);
    ret = appManager.start("cmaftestapp/CmafTestAppProxy");
    QVERIFY(true == ret);

    if ( ret == true )
    {
        QThread::sleep(5);
        QVERIFY(true == appManager.destroy("cmaftestapp/CmafTestAppProxy"));
        QThread::sleep(5);
        QVERIFY(false == Util::isProcessRunning("cmaftestapp"));
    }
}
