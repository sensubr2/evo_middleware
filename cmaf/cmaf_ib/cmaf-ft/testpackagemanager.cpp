#include <QTest>
#include <QThread>
#include <QDir>
#include <QFile>
#include <QDataStream>
#include <QStorageInfo>
#include <QDBusInterface>
#include <QDBusPendingCall>

#include "testpackagemanager.h"
#include "cmaf_interface.h"
#include "cmafpackageinforesponse.h"
#include "cmafpackagelistresponse.h"
#include "cmafinstallresponse.h"
#include "cmafpackageversionresponse.h"
#include "util.h"

namespace PackageManagerTests {
    const static QString HDD = "hdd";
    const static QString FLASH = "flash";
    const static QString MIXED = "mixed";
    const static QString EXT2_FSTYPE = "ext2";
    const static QString EXT4_FSTYPE = "ext4";
    const static int KEY_BACK_REPEAT_COUNT = 1;
}

//verifies if CMAF is running or not and then executes the test cases.
void TestPackageManager::initTestCase()
{
    QVERIFY(true == Util::isProcessRunning("cmaf_app"));
}

//Method to test Invalid Package Installation.
void TestPackageManager::testInvalidPackageInstall()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.install("INVALID_PATH/TO/APP");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    QVERIFY("failure" == resp.status());
    QVERIFY("INVALID_PATH/TO/APP" == resp.clientContext());
    QVERIFY("Package not installed" == resp.errorMessage());
}

void TestPackageManager::cleanup()
{
    //cleanup() will be called after every test case.
    //clean up of testMaxHDDStorageQuotaUsed test case.
    if ( QFile::exists("/mnt/flash/cmaf/hdd/tmp_blob") )
    {
        qDebug() << "deleting tem_blob file in hdd.";
        QFile::remove("/mnt/flash/cmaf/hdd/tmp_blob");
    }
    //clean up of testMaxFlashStorageQuotaUsed test case
    if ( QFile::exists("/mnt/flash/tmp_blob") )
    {
        qDebug() << "deleting tem_blob file in flash.";
        QFile::remove("/mnt/flash/tmp_blob");
    }
}

//verifies storage location of apps based on config.json configuration.
void TestPackageManager::testStorageMode()
{
    QString storage_mode = Util::getConfiguredStorageMode("config.json");

    // storage_mode = flash --> all external apps stored in flash storage.
    // storage_mode = hdd  --> all external apps stored in HDD storage.
    // storage_mode = mixed --> external apps are stored in flash or HDD
    //                         based on the storage-mode parsed in package manifest
    // default apps are no longer copied to the 'apps' folder.
    QString cmafValidInstallPath = "/mnt/flash/cmaf/flash";
    QString cmafInValidInstallPath = "/mnt/flash/cmaf/hdd/externalapps/";

    //read 'storage_mode' property from config file. update the valid and invalid paths accordingly.
    if ( 0 == PackageManagerTests::HDD.compare(storage_mode,Qt::CaseInsensitive) )
    {
        //testhddinstall.zip is installed to hdd in 'hdd' or 'mixed' mode
        cmafValidInstallPath = "/mnt/flash/cmaf/hdd";
        cmafInValidInstallPath = "/mnt/flash/cmaf/flash/externalapps/";
    }
    else if ( 0 == PackageManagerTests::FLASH.compare(storage_mode,Qt::CaseInsensitive) )
    {
        //testflashinstall.zip is installed to flash in 'flash' or 'mixed' mode
        cmafValidInstallPath = "/mnt/flash/cmaf/flash";
        cmafInValidInstallPath = "/mnt/flash/cmaf/hdd/externalapps/";
    }
    else if ( 0 == PackageManagerTests::MIXED.compare(storage_mode,Qt::CaseInsensitive) )
    {
        // 'mixed' mode can have apps both in flash and hdd, so making 'no-such-dir' as invalidpath
        cmafValidInstallPath = "/mnt/flash/cmaf/flash";
        cmafInValidInstallPath = "/mnt/flash/cmaf/flash/externalapps/no-such-dir";
    }

    //make sure atleast one app is installed in flash and hdd
    //testflashinstall.zip manifest contains "storage-mode": "flash"
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.install("file:///NDS/cmaf/resources/testflashinstall.zip");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    if ( resp.status() != "success" )
    {
        qDebug() << "Install of testflashinstall failed";
    }
    QVERIFY(resp.status() == "success");
    QThread::sleep(2);

    //testhddinstall.zip manifest contains "storage-mode": "hdd"
    event = packageManager.install("file:///NDS/cmaf/resources/testhddinstall.zip");
    QVERIFY(true == event.isValid());
    resp.UpdateCmafInstallResponse(event);
    if ( resp.status() != "success" )
    {
        qDebug() << "Install of testhddinstall failed";
    }

    QVERIFY(resp.status() == "success");
    QThread::sleep(2);

    QDir correctDir(cmafValidInstallPath + "/externalapps/");
    QDir wrongDir(cmafInValidInstallPath);
    qDebug() << "correct path : " << correctDir;
    qDebug() << "wrong path : " << wrongDir;
    QFileInfoList cList = correctDir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);
    QFileInfoList wList = wrongDir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);

    QVERIFY(wList.size() == 0);
    QVERIFY(cList.size() > 0);
}

//tests the edge case of cmaf exceding its configured disk quota
//when storage_mode='hdd' in config.json.
//Must run before 'TestPackageManager::testStorageMode()' test.
void TestPackageManager::testMaxHDDStorageQuotaUsed()
{
    const QString path        = "/mnt/flash/cmaf/hdd";
    const QString tmpFileName = path + "/tmp_blob";
    const QStorageInfo sInfo  = QStorageInfo(path);
    bool  status              = false;

    qDebug() << "device : " << QString::fromStdString(sInfo.device().toStdString());
    qDebug() << "root path : " << sInfo.rootPath();
    qDebug() << "fs type : " << sInfo.fileSystemType();
    qDebug() << "Total Size of device partition : " << sInfo.bytesTotal() << " bytes";
    //size reserved for CMAF
    long long cmaf_max_size = ((CMAF_MAX_HDD_SIZE * sInfo.bytesTotal())/100);
    qDebug() << "CMAF_MAX_HDD_SIZE : " << CMAF_MAX_HDD_SIZE << ", cmaf_max_size : " << cmaf_max_size << " bytes";

    QString storage_mode = Util::getConfiguredStorageMode("config.json");
    bool canTest = false;

    if ( (0 == PackageManagerTests::HDD.compare(storage_mode,Qt::CaseInsensitive)) ||
         (0 == PackageManagerTests::MIXED.compare(storage_mode,Qt::CaseInsensitive)) )
    {
        canTest = true;
    }
    qDebug() << "Configured cmaf storage_mode: " << storage_mode;

    if ( !sInfo.isValid() || !sInfo.isReady() )
    {
        qDebug() << " Failed in QStorageInfo isValid : " << sInfo.isValid() << " isReady : "<< sInfo.isReady();
        canTest = false;
    }

    qDebug() << "can test quota size? : " << canTest;

    if ( canTest )
    {
        //fill up cmaf quota on hdd.
        qlonglong currentSize = Util::sizeOffolder(path);
        qlonglong bytesToWrite = 0;

        if ( currentSize < cmaf_max_size )
        {
            bytesToWrite = cmaf_max_size - currentSize;
        }

        qDebug() << "currentSize : " << currentSize << " bytesToWrite"<< bytesToWrite;
        status = Util::WriteToFile(tmpFileName, bytesToWrite);

        qDebug() <<"Writing junk data to File, status: "<<status;
        QVERIFY(true == status);

        currentSize = Util::sizeOffolder(path);
        qDebug() << "After writing junk data, currentSize : " << currentSize << " cmaf_max_size: "<<cmaf_max_size;

        if ( currentSize >= cmaf_max_size )
        {
            //install app should fail.
            CMAFInterface  packageManager(CMAFInterface::PackageManager);
            CmafEvent event =
                packageManager.install("file:///NDS/cmaf/resources/testhddinstall.zip");
            QVERIFY(true == event.isValid());
            CmafInstallResponse resp(event);
            QVERIFY("failure" == resp.status());
        }
    }
}

//tests the edge case of cmaf exceding its configured flash quota
//Must run before 'TestPackageManager::testStorageMode()' test.
void TestPackageManager::testMaxFlashStorageQuotaUsed()
{
    const QString path        = "/mnt/flash";
    const QString tmpFileName = path + "/tmp_blob";
    const QStorageInfo sInfo  = QStorageInfo(path);
    bool  status              = false;

    qDebug() << "device : " << QString::fromStdString(sInfo.device().toStdString());
    qDebug() << "root path : " << sInfo.rootPath();
    qDebug() << "fs type : " << sInfo.fileSystemType();
    qDebug() << "Total Size of device partition : " << sInfo.bytesTotal() << " bytes";
    //size reserved for CMAF
    long long cmaf_max_size = ((CMAF_MAX_FLASH_SIZE * sInfo.bytesTotal())/100);
    qDebug() << "CMAF_MAX_FLASH_SIZE : " << CMAF_MAX_FLASH_SIZE << ", cmaf_max_size : " << cmaf_max_size << " bytes";


    QString storage_mode = Util::getConfiguredStorageMode("config.json");
    bool canTest = false;

    if ( (0 == PackageManagerTests::FLASH.compare(storage_mode,Qt::CaseInsensitive)) ||
         (0 == PackageManagerTests::MIXED.compare(storage_mode,Qt::CaseInsensitive)) )
    {
        canTest = true;
    }

    if ( !sInfo.isValid() || !sInfo.isReady() )
    {
        qDebug() << " Failed in QStorageInfo isValid : " << sInfo.isValid() << " isReady : "<< sInfo.isReady();
        canTest = false;
    }

    qDebug() << "can test quota size? : " << canTest;
    if ( canTest )
    {
        //fill up cmaf quota on flash.
        qlonglong currentSize = Util::sizeOffolder(path);
        qlonglong bytesToWrite = 0;
        if ( currentSize < cmaf_max_size )
        {
            bytesToWrite = cmaf_max_size - currentSize;
        }

        qDebug() << "currentSize : " << currentSize << " bytesToWrite"<< bytesToWrite;
        status = Util::WriteToFile(tmpFileName, bytesToWrite);

        qDebug() <<"Writing junk data to File, status: "<<status;
        QVERIFY(true == status);

        currentSize = Util::sizeOffolder(path);
        qDebug() << "After writing junk data, currentSize : " << currentSize << " cmaf_max_size: "<<cmaf_max_size;

        if ( currentSize >= cmaf_max_size )
        {
            //install app should fail.
            CMAFInterface  packageManager(CMAFInterface::PackageManager);
            CmafEvent event =
                packageManager.install("file:///NDS/cmaf/resources/testflashinstall.zip");
            QVERIFY(true == event.isValid());
            CmafInstallResponse resp(event);
            QVERIFY("failure" == resp.status());
        }
    }

}


//Method to test valid Package Installation.
void TestPackageManager::testValidPackageInstall()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event =
        packageManager.install("file:///NDS/cmaf/testinstallPackageService.zip");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    QVERIFY("success" == resp.status());
    QVERIFY("file:///NDS/cmaf/testinstallPackageService.zip" ==
            resp.clientContext());
}

//Method to test valid Package uninstall.
void TestPackageManager::testValidUninstall()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event =
        packageManager.uninstall("googtest");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    QVERIFY("success" == resp.status());
}

//Method to test installation of QML app package with plugin
void TestPackageManager :: testInstallQMLAppWithPlugin()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.install("file:///NDS/cmaf/resources/testinstallPackageWithPlugin.zip");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    QVERIFY("success" == resp.status());
}

//Method to test Invalid Package uninstall.
void TestPackageManager::testInvalidUninstall()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.uninstall("INVALID_ID");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    QVERIFY("failure" == resp.status());
}

//Method to test valid Package version.
void TestPackageManager::testValidPackageversion()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.version("epgapp", "1.0");
    QVERIFY(true == event.isValid());
    CmafPackageVersionResponse resp(event);
    QVERIFY("true" == resp.result());
}

//Method to test Invalid Package Version.
void TestPackageManager::testInvalidPackageVersion()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.version("AppSeqService", "0");
    QVERIFY(true == event.isValid());
    CmafPackageVersionResponse resp(event);
    QVERIFY("FALSE" == resp.result());
}

//Method to test Valid Package Information.
void TestPackageManager::testValidPackageInfo()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent packagevent = packageManager.packageInformation("epgapp");
    QVERIFY(true == packagevent.isValid());
    CmafPackageInfoResponse response(packagevent);
    QVERIFY("success" == response.status());
    QVERIFY("epgapp" == response.packageId());
    QVERIFY("EPG App" == response.PackageName());
    QVERIFY("1.0" == response.PackageVersion());
}

//Method to test PackageList and if it contains the packageId of the installed Package.
void TestPackageManager::testPackageList()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event =
        packageManager.install("file:///NDS/cmaf/testinstallPackageService.zip");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    if(resp.status() == "success"){
        CmafEvent packagevent = packageManager.packageList();
        QVERIFY(true == packagevent.isValid());
        CmafPackageListResponse response(packagevent);
        QVERIFY(response.count() > 0);
        QVERIFY(response.packagelist().contains("googtest"));
    }
}

//Method is used to test the UI upgradation
void TestPackageManager::testUIUpgrade()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.install("file:///NDS/cmaf/resources/testUpgradeUI_1.zip");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    QVERIFY(resp.status() == "success");
    event = packageManager.install("file:///NDS/cmaf/resources/testUpgradeUI_2.zip");
    QVERIFY(true == event.isValid());
    resp.UpdateCmafInstallResponse(event);
    QVERIFY(resp.status() == "success");
    QThread::sleep(5);
    event = packageManager.version("testUpgradeUI", "2.0");
    QVERIFY(true == event.isValid());
    CmafPackageVersionResponse respVersion(event);
    QVERIFY("true" == respVersion.result());
}

//Method is used to test the service upgradation
void TestPackageManager::testServiceUpgrade()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.install("file:///NDS/cmaf/resources/testServiceUpgrade_1.zip");
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    QVERIFY(resp.status() == "success");
    event = packageManager.install("file:///NDS/cmaf/resources/testServiceUpgrade_2.zip");
    QVERIFY(true == event.isValid());
    resp.UpdateCmafInstallResponse(event);
    QVERIFY(resp.status() == "success");
    QThread::sleep(5);
    event = packageManager.version("SampleService", "2.0");
    QVERIFY(true == event.isValid());
    CmafPackageVersionResponse respVersion(event);
    QVERIFY("true" == respVersion.result());
}

void TestPackageManager::testBackKey()
{
    CMAFInterface appManager(CMAFInterface::AppProxyManager);
    bool bRet = appManager.start("googtest/UnityWebAppProxy");
    QThread::sleep(15);
    QVERIFY(true == bRet);
    QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
    interface.asyncCall("keyPressEvent",Qt::Key_Back ,QString() ,false , PackageManagerTests::KEY_BACK_REPEAT_COUNT);
    QThread::sleep(15);
    CMAFInterface packageManager(CMAFInterface::PackageManager);
    CmafEvent packagevent = packageManager.packageInformation("epgapp");
    QVERIFY(true == packagevent.isValid());
    CmafPackageInfoResponse response(packagevent);
    QVERIFY(true == response.isAppInFocus("EpgAppProxy"));
}

void TestPackageManager:: testHtmlLaunchWithoutBlinkLauncher()
{
    /*TODO(pkarnama): Restart of BlinkLauncher leads to kernel crash in skynz target.
      This testcase will be enabled, once the resource cleanup are done in browser.
     */

#if 0
    CMAFInterface serviceProxyManager(CMAFInterface::ServiceProxyManager);

    bool blinkRunning = Util::isProcessRunning("BlinkLauncher");

    if(blinkRunning == true)
    {
        /* destroy BlinkLauncher service */
        QVERIFY(true == serviceProxyManager.destroy("BlinkLauncher/BlinkLauncher"));
        QThread::sleep(5);
        QVERIFY(false == Util::isProcessRunning("BlinkLauncher"));
    }

    CMAFInterface appManager(CMAFInterface::AppProxyManager);
    appManager.start("googtest/UnityWebAppProxy");
    QThread::sleep(5);
    QVERIFY(false == Util::isProcessRunning("googtest"));

    if(blinkRunning == true)
    {
        /* start BlinkLauncher again */
        QVERIFY(true == serviceProxyManager.start("BlinkLauncher/BlinkLauncher"));
        QThread::sleep(5);
        blinkRunning = Util::isProcessRunning("BlinkLauncher");
        if ( blinkRunning == false )
        {
            qDebug() <<"Failed to restart BlinkLauncher service";
        }
        QVERIFY(true == blinkRunning);
    }
#endif
}

//cleanup test case
void TestPackageManager::cleanupTestCase()
{
    bool status = false;
    static const QStringList appsToUinstall = (QStringList() <<"googtest"<<"SampleService"<<"testUpgradeUI"<<"testflashinstall"<<"testhddinstall");
    status = Util::uninstall(appsToUinstall);
    if ( false == status )
    {
        QFAIL("TestPackageManager::cleanupTestCase uninstall failed");
    }
}


