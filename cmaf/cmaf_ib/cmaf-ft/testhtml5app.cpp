
#include <QTest>
#include <QThread>
#include "testhtml5app.h"
#include "util.h"
#include "cmaf_interface.h"
#include "cmafpackagelistresponse.h"
#include "cmafinstallresponse.h"

//tests if CMAF is running and impliments the tests if its running else not.
void TestHtmlApp::initTestCase()
{
    QVERIFY(true == Util::isProcessRunning("cmaf_app"));

    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event =
        packageManager.install("file:///NDS/cmaf/testinstallPackageService.zip");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    if ( resp.status() == "success" )
    {
        CmafEvent packagevent = packageManager.packageList();
        QVERIFY(true == packagevent.isValid());
        CmafPackageListResponse response(packagevent);
        QVERIFY(response.count() > 0);
        QVERIFY(response.packagelist().contains("googtest"));
    }

}

//tests the html5 application is launched.
void TestHtmlApp::testHtmlAppStartStop()
{
    // CMAFInterface to appManager
    CMAFInterface appManager(CMAFInterface::AppProxyManager);
    QVERIFY(true == appManager.start("googtest/UnityWebAppProxy"));
    bool ret = Util::isProcessRunning("googtest");
    if (true == ret) {
        QThread::sleep(10);
    }
    if(ret == true)
    {
      QVERIFY(true == appManager.destroy("googtest/UnityWebAppProxy"));
      QThread::sleep(5);
      QVERIFY(false == Util::isProcessRunning("googtest"));
    }
}

//test to relaunch the html5 application
void TestHtmlApp::testRelaunchOfHtmlApp()
{
    CMAFInterface appManager(CMAFInterface::AppProxyManager);
    QVERIFY(true == appManager.start("googtest/UnityWebAppProxy"));

    bool ret = Util::isProcessRunning("googtest");
    if (true == ret) {
        QThread::sleep(10);
    }

    if(ret == true)
    {
      QVERIFY(true == appManager.destroy("googtest/UnityWebAppProxy"));
      QThread::sleep(5);
      QVERIFY(false == Util::isProcessRunning("googtest"));
    }

}

//cleanup test case
void TestHtmlApp::cleanupTestCase()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event;

    event = packageManager.uninstall("googtest");
    QThread::sleep(5);

    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    QVERIFY("success" == resp.status());

}

