/**
 * The Class TestPackageManager contains all the meathods that are required to test the
 * PackageManagerService of CMAF.
 */

#ifndef TESTPACKAGEMANAGER_H
#define TESTPACKAGEMANAGER_H
#include <QObject>

class TestPackageManager : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void testInvalidPackageInstall();
    void testMaxHDDStorageQuotaUsed();
    void testMaxFlashStorageQuotaUsed();
    void testValidPackageInstall();
    void testStorageMode();
    void testValidUninstall();
    void testInvalidUninstall();
    void testValidPackageversion();
    void testInvalidPackageVersion();
    void testValidPackageInfo();
    void testPackageList();
    void testUIUpgrade();
    void testServiceUpgrade();
    void cleanup();
    void testHtmlLaunchWithoutBlinkLauncher();
    void testBackKey();
    void testInstallQMLAppWithPlugin();
    void cleanupTestCase();
};

#endif // TESTPACKAGEMANAGER_H
