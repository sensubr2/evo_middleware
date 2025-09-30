#include <QCoreApplication>
#include <QTest>
#include "util.h"
#include "cmaf_interface.h"
#include "testqmlapp.h"
#include "testpackagemanager.h"
#include "testservice.h"
#include "cmaflistener.h"
#include <QDebug>
#include <QObject>
#include <QStringList>
#include "testhtml5app.h"
#ifdef EVO_JVM_TEST_ENABLED
#include "testevojvmcontainer.h"
#include "testevojvmapp.h"
#endif
#include "testcmafservice.h"
#include "cmaftest_sdlmservice.h"

#ifdef SYSTEMD_ENABLED
static const QStringList cmafServicesList = (QStringList() << "BlinkLauncher" << "SDLM_Service" );
#else
static const QStringList cmafServicesList = (QStringList() << "SDLM_Service" );
#endif

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);
    qDebug() << "STARTING CMAF FT";

    //gets the instance of CmafListener.
    CmafListener *cmaf = CmafListener::getInstance();

#ifdef EVO_JVM_TEST_ENABLED
    //tests the Evolution Java application
    TestEvoJvmApp testEvoNat;
    QTest::qExec(&testEvoNat, argc, argv);

    TestEvoJvmContainer testEvoContainer;
    QTest::qExec(&testEvoContainer, argc, argv);
#endif
    /* Changed the order of tests, in a way QML based apps are tested first
     followed by HTML apps. This is to adjust with the reduced device memory
     configured with latest kernel [samsung_7252s3_kernel/V0006/OS880SK.img]
     Note: Device memory is reduced from 512MB to 352MB.*/
    //tests the Qml based ui application.
    TestQmlApp test;
    QTest::qExec(&test, argc, argv);

    //tests the packageManagerService of CMAF
    TestPackageManager testPackageManager;
    QTest::qExec(&testPackageManager, argc, argv);

    //tests the services of CMAF
    TestService testService;
    QTest::qExec(&testService, argc, argv);

    //test SDLM Service
    TestSDLMService testSdlmService;
    QTest::qExec(&testSdlmService, argc, argv);

    /*This test case is a generic test to check if the service is running.
      In future we can extend this test to validate newly added services to cmaf */
    TestCmafService testCmafSrv( cmafServicesList );
    QTest::qExec(&testCmafSrv, argc, argv);

    //tests the html5 based application
    TestHtmlApp testHtml5;
    QTest::qExec(&testHtml5, argc, argv);

}

