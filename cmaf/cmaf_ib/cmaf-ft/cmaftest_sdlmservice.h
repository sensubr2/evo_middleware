/**
 * The Class TestSDLMService has meathod to test the start and stop of a service,
 * and serviceManager of CMAF.
 */

#ifndef TEST_SDLMSERVICE
#define TEST_SDLMSERVICE
#include "cmafevent.h"
#include <QDBusConnection>
#include "msc_interface.h"
#include <QObject>
#include <QDBusConnection>
#include "msc_interface.h"
#include "testcmafservice.h"
#include <QString>


class TestSDLMService : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void testSDLMInstallApps();

    /* This test is used to test any cvtMsg process Failed */
    void testSDLMFailedCVTs();
    /* This test is used to test the IP related cvtMsg processing successfully or not*/
    void testSDLMInstallIPApp();
    /* This test is used to test the IP related cvtMsg processing successfully or not for invalid URL*/
    void testSDLMInstallInvalidIPApp();
    /* This test is used to test the crx package cvtMsg processing successfully or not for valid signing package*/
    void testSDLMInstallCrxPackage();
    /* This test is used to test the crx package cvtMsg processing successfully or not for invalid signing package*/
    void testSDLMInstallInvalidCrxPackage();
    /* This test depends on AppCatalog update with any existing package in MHC
      to be removed and then running the CMAF functional test. */
    void testSDLMUnInstalledApps();
    void testSDLMPlatformVersion();
    void testPlatformVersionParserInvalidPaitVersion();
    /* This test is used to displays the SDLM service diagnostics */
    void testSDLMDiagnostics();

    /* Cleanup test case */
    void cleanupTestCase();
    /* This test queries the sdlm_client "getPaitStatus" api to check the reason for
       pait module failure to aquire and also notifies if it is aquired */
    void testPaitStatus();

public slots:
    void notifyVsCVTSlotVerifyUnInstalledPackages(const QString &cvtMsg);
    QString convertPaitStatusToString(int pait_status);
};
#endif // TEST_SDLMSERVICE
