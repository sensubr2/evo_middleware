#include <QTest>
#include "cmaftest_sdlmservice.h"
#include "cmaf_interface.h"
#include "util.h"
#include <QtXml>
#include "msc_interface.h"
#include "cmafpackageversionresponse.h"
#include "cmafinstallresponse.h"
#include <QThread>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonValue>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QSignalSpy>
#include "platformVersionParser.h"

#include "sdlm_service_interface.h"

//PAIT file is downloaded by mhc_sdlm_client at this location
static const QString MHC_SDLM_PAIT_PATH = "/mnt/flash/sdlm/pait.xml";

//tests if CMAF is running and impliments the tests if its running else not.
void TestSDLMService::initTestCase()
{
    QVERIFY(true == Util::isProcessRunning("cmaf_app"));
}

//this method tests the applications in PAIT are downloaded properly or not
void TestSDLMService::testSDLMInstallApps()
{
    QDomDocument xmlDoc;
    QFile xmlFile(MHC_SDLM_PAIT_PATH);

    QVERIFY (true == (xmlFile.open(QIODevice::ReadOnly) && xmlDoc.setContent(&xmlFile)));

    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    QDomNodeList apps = xmlDoc.elementsByTagName("application");

    for (int i = 0; i < apps.size(); i++)
    {
        QDomNode appNode = apps.item(i);
        QDomNamedNodeMap appAttributes = appNode.attributes();
        QDomNode appId = appAttributes.namedItem("app_id");
        QString appIdValue = appId.nodeValue();

        QDomNode version = appAttributes.namedItem("version");
        QString versionValue = version.nodeValue();

        CmafEvent event = packageManager.version(appIdValue, versionValue);
        QVERIFY(true == event.isValid());
        CmafPackageVersionResponse resp(event);

        if (resp.result() == "FALSE")
        {
            qDebug() << appIdValue <<" " << versionValue << " Package Upgrade failed";
        }

        if("Package not installed" == resp.getErrorMessage())
        {
            qDebug() << appIdValue <<" " << versionValue << " Package install failed";
        }

        QVERIFY("true" == resp.result());

        /*if download type is critical we are checking if it is running */
        QDomNode downloadType = appAttributes.namedItem("downloadtype");
        QString  downloadValue = downloadType.nodeValue();
        if ( downloadValue == "immediate" )
        {
             QVERIFY( true == Util::isProcessRunning( appIdValue ) );
        }
    }
}

/*
 This method tests the applications which are removed in PAIT are uninstalled or not.
 This test depends on AppCatalog update with any existing package in MHC
 to be removed and then running the CMAF functional test.
*/


void TestSDLMService::testSDLMUnInstalledApps()
{
    int clientHandle;
    CMAFInterface  packageManager(CMAFInterface::PackageManager);

    CiscoIbMSCInterface *ibmscInterface = new CiscoIbMSCInterface("cisco.ib", "/cisco/ib", QDBusConnection::sessionBus(), this);

    connect(ibmscInterface, SIGNAL(notifyVsCVT(const QString &)),this,SLOT(notifyVsCVTSlotVerifyUnInstalledPackages(const QString &)));
    clientHandle = ibmscInterface->createClient("test_app_removal");

    /* Wait for the vsCVT message notifications */
    QTest::qWait(5000);
    ibmscInterface->destroyClient(clientHandle);
    delete ibmscInterface;
}

void TestSDLMService::notifyVsCVTSlotVerifyUnInstalledPackages(const QString &cvtMsg)
{
    QString pkgId;
    QString pkgAction;
    QString pkgVersion;
    CMAFInterface  packageManager(CMAFInterface::PackageManager);

    QJsonDocument jsonDoc = QJsonDocument::fromJson( cvtMsg.toUtf8() );
    if ( jsonDoc.isObject() )
    {
        QJsonObject jsonObj = jsonDoc.object();

        QJsonValue jsonVal = jsonObj["Identifier"];
        if ( jsonVal.isString() )
        {
            pkgId = jsonVal.toString();
        }

        jsonVal = jsonObj["PackageAction"];
        if ( jsonVal.isString() )
        {
            pkgAction = jsonVal.toString();
        }

        jsonVal = jsonObj["Version"];
        if ( jsonVal.isString() )
        {
            pkgVersion = jsonVal.toString();
        }

        if( pkgAction.compare("uninstall") == 0 )
        {
            CmafEvent event = packageManager.version(pkgId, pkgVersion);
            QVERIFY(true == event.isValid());

            CmafPackageVersionResponse resp(event);
            if ("Package not installed" != resp.getErrorMessage())
            {
                qDebug() << pkgId <<" " << pkgVersion << " Package Uninstall failed";
            }

            QVERIFY("Package not installed" == resp.getErrorMessage());
        }
    }
}

/* This method converts the pait status receieved from dbus to the
 * appropriate string value of the status .This should be in sync with
 * the enum values of SDLM_PAIT_MODULE_STATUS in mhc_sdlm_client */
QString TestSDLMService::convertPaitStatusToString(int pait_status)
{
    QString pait_status_string ="";
    switch ( pait_status )
    {
        case 0:
            pait_status_string = "SDLM_NO_MODULE_EVENTS_RECIEVED";
            break;
        case 1:
            pait_status_string = "SDLM_PAIT_MODULE_AQUIRED";
            break;
        case 2:
            pait_status_string = "SDLM_PAIT_MODULE_TIMEDOUT";
            break;
        case 3:
            pait_status_string = "SDLM_PAIT_MODULE_NOT_AQUIRED";
            break;
        case 4:
            pait_status_string = "SDLM_PAIT_AQ_PARSING_SUCCEESS";
            break;
        case 5:
            pait_status_string = "SDLM_PAIT_AQ_PARSING_FAILED";
            break;
        case 6:
            pait_status_string = "SDLM_PAIT_INVALID_CLIENT_HANDLE";
            break;
        case 7:
            pait_status_string = "SDLM_AC_AQUIRED";
            break;
        case 8:
            pait_status_string = "SDLM_AC_TIMEDOUT";
            break;
        case 9:
            pait_status_string = "SDLM_AC_WAITING";
            break;
        case 10 :
            pait_status_string = "SDLM_SESSION_SUSPENDED";
            break;
        case 11 :
            pait_status_string = "SDLM_SESSION_RESUMED";
            break;
        case 12 :
            pait_status_string = "SDLM_SESSION_CLOSED";
            break;
        case 13 :
            pait_status_string = "SDLM_UNKNOWN_ERROR";
            break;
        default:
           qDebug() << "Failure status of Pait is unknown";
        break;
    }
    return pait_status_string ;
}


/* This method tests if the platform version of the application is less than or equal to the
.* platform version of the core and verifies with the package manager
.* if the application is downloaded or not*/

void TestSDLMService::testSDLMPlatformVersion()
{
    QDomDocument xmlDoc;
    QFile xmlFile(MHC_SDLM_PAIT_PATH);

    QVERIFY (true == (xmlFile.open(QIODevice::ReadOnly) && xmlDoc.setContent(&xmlFile)));
    QDomNodeList apps = xmlDoc.elementsByTagName("application");

    int clientHandle;
    QString version;
    CMAFInterface  packageManager(CMAFInterface::PackageManager);

    CiscoIbMSCInterface *ibmscInterface = new CiscoIbMSCInterface("cisco.ib", "/cisco/ib", QDBusConnection::sessionBus(), this);
    clientHandle = ibmscInterface->createClient("test_platform_Version");
    QString corePlatformVersion = ibmscInterface->getPlatformVersion(clientHandle);

    ibmscInterface->destroyClient(clientHandle);
    delete ibmscInterface;

    PlatformVersionParser platformVerParser(corePlatformVersion);

    for ( int i = 0; i < apps.size(); i++ )
    {
        QDomNode appNode = apps.item(i);
        QDomNamedNodeMap appAttributes = appNode.attributes();
        QDomNode appId = appAttributes.namedItem("app_id");
        QString appIdValue = appId.nodeValue();

        QDomNode version = appAttributes.namedItem("version");
        QString versionValue = version.nodeValue();

        QDomNode depensNode = appNode.namedItem("depends");
        QDomNamedNodeMap dependsAttributes = depensNode.attributes();
        QDomNode platformVersionNode = dependsAttributes.namedItem("platformversion");
        QString paitPlatformVersion = platformVersionNode.nodeValue();

        qDebug() << "PAIT platformVersion: " << paitPlatformVersion;

        bool isSame = platformVerParser.isPlatformVersionSame( paitPlatformVersion );
        if ( isSame == true )
        {
            CmafEvent event = packageManager.version(appIdValue, versionValue);
            QVERIFY(true == event.isValid());
            CmafPackageVersionResponse resp(event);
            QVERIFY("true" == resp.result());
        }
        else
        {
            CmafEvent event = packageManager.version(appIdValue, versionValue);
            QVERIFY(true == event.isValid());
            CmafPackageVersionResponse resp(event);
            QVERIFY("FALSE" == resp.result());
        }
    }

}

/*TO DO Move to Unit Test file when Unit test is developed for sdlm_service This validates the PlatformVersionParser*/
/* @@MH Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2015 14:17:13@ */
void TestSDLMService::testPlatformVersionParserInvalidPaitVersion()
{
    QString str("@@MH Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2015 14:17:13@");
    PlatformVersionParser platformVerParser(str);

    // Invalid tokens
    QString paitPlatfromVer("@@MH Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@release@");
    QVERIFY(false == platformVerParser.isPlatformVersionSame(paitPlatfromVer));

    // Core string mismatch
    paitPlatfromVer = "@@Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2015 14:17:13@";
    QVERIFY(false == platformVerParser.isPlatformVersionSame(paitPlatfromVer));

    // Incorrect ObjectVer
    paitPlatfromVer = "@@MH Core@Ver@CI.28.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2015 14:17:13@";
    QVERIFY(false == platformVerParser.isPlatformVersionSame(paitPlatfromVer));

    // CI version greater than ref
    paitPlatfromVer = "@@MH Core@ObjectVer@CI.30.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2015 14:17:13@";
    QVERIFY(false == platformVerParser.isPlatformVersionSame(paitPlatfromVer));

    // target mismatch
    paitPlatfromVer = "@@MH Core@ObjectVer@CI.28.29.03@REF_BCM7356_LNUX_02@release@Jul 16 2015 14:17:13@";
    QVERIFY(false == platformVerParser.isPlatformVersionSame(paitPlatfromVer));

    // build type mismatch
    paitPlatfromVer = "@@MH Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@debug@Jul 16 2015 14:17:13@";
    QVERIFY(false == platformVerParser.isPlatformVersionSame(paitPlatfromVer));

    // date greter than ref
    paitPlatfromVer = "@@MH Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2016 14:17:13@";
    QVERIFY(false == platformVerParser.isPlatformVersionSame(paitPlatfromVer));

    // All empty (allow installation of apps)
    paitPlatfromVer = "@@@@@@@@";
    QVERIFY(true == platformVerParser.isPlatformVersionSame(paitPlatfromVer));
}

void TestSDLMService::testSDLMFailedCVTs()
{
    int failedCount;
    ComCiscoVssSDLM_ServiceInterface *sdlmInterface = new ComCiscoVssSDLM_ServiceInterface("com.cisco.vss.SDLM_Service","/com/cisco/vss/SDLM_Service",QDBusConnection::sessionBus(), this);
    QStringList failedCVTList = sdlmInterface->getFailedCVTMessages();

    failedCount = failedCVTList.count();
    qDebug()<<"testSDLMFailedCVTs with failedCount: "<< failedCount;
    foreach(QString failedCVT, failedCVTList)
    {
        qDebug()<<"VSCVT: "<< failedCVT;
    }
    QVERIFY(0 == failedCount);
}

void TestSDLMService::testPaitStatus()
{
    int clientHandle;
    QString statusString = "";

    CiscoIbMSCInterface *ibmscInterface = new CiscoIbMSCInterface("cisco.ib", "/cisco/ib", QDBusConnection::sessionBus(), this);
    clientHandle = ibmscInterface->createClient("test_pait_status");
    int paitStatusValue= ibmscInterface->getPaitStatus(clientHandle);

    ibmscInterface->destroyClient(clientHandle);
    delete ibmscInterface;

    statusString = convertPaitStatusToString(paitStatusValue);
    if ( statusString != "SDLM_PAIT_AQ_PARSING_SUCCEESS" )
    {
        qDebug() << "pait module status = " << statusString ;
    }

    QVERIFY ("SDLM_PAIT_AQ_PARSING_SUCCEESS" == statusString );
}

void TestSDLMService::testSDLMInstallIPApp()
{
    ComCiscoVssSDLM_ServiceInterface *sdlmInterface = new ComCiscoVssSDLM_ServiceInterface("com.cisco.vss.SDLM_Service","/com/cisco/vss/SDLM_Service",QDBusConnection::sessionBus(), this);
    QString cvtMsg = "{   \"Source\":       \"HTTP\",  \"ObjectContent\":        \"app-pkgInfo\",  \"Name\": \"testPackage.zip\",         \"Version\":      \"0.1\",  \"Identifier\":   \"testPackage\",     \"FileURI\":      \"http://10.225.83.27/app/testPackage.zip\",         \"PlatformVersion\":      \"@@MH Core@ObjectVer@@@release@Jul 16 2015 14:17:13@\",  \"PackageAction\":        \"install\",      \"DownloadAction\":       \"non-critical\" }";
    sdlmInterface->processCVTMsg(cvtMsg);
    QThread::sleep(30);
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.version("testPackage", "0.1");
    QVERIFY(true == event.isValid());
    CmafPackageVersionResponse resp(event);
    QVERIFY("true" == resp.result());
}

void TestSDLMService::testSDLMInstallInvalidIPApp()
{
    ComCiscoVssSDLM_ServiceInterface *sdlmInterface = new ComCiscoVssSDLM_ServiceInterface("com.cisco.vss.SDLM_Service","/com/cisco/vss/SDLM_Service",QDBusConnection::sessionBus(), this);
    QString cvtMsg = "{   \"Source\":       \"HTTP\",  \"ObjectContent\":        \"app-pkgInfo\",  \"Name\": \"testPackage_invalid.zip\",         \"Version\":      \"2.0\",  \"Identifier\":   \"testPackage_invalid\",     \"FileURI\":      \"http://10.225.83.27/app/testPackage_invalid.zip\",         \"PlatformVersion\":      \"@@MH Core@ObjectVer@@@release@Jul 16 2015 14:17:13@\",  \"PackageAction\":        \"install\",      \"DownloadAction\":       \"non-critical\" }";
    sdlmInterface->processCVTMsg(cvtMsg);
    QThread::sleep(80);
    QStringList failedCVTList = sdlmInterface->getFailedCVTMessages();
    QStringList pkgIdList;
    foreach(QString failedCVT, failedCVTList)
    {
        qDebug()<<__FUNCTION__<<failedCVT;
        QJsonDocument jsonDoc = QJsonDocument::fromJson( failedCVT.toUtf8() );
        if ( jsonDoc.isObject() )
        {
            QJsonObject jsonObj = jsonDoc.object();
            QJsonValue jsonVal = jsonObj["packageId"];
            if ( jsonVal.isString() )
            {
                pkgIdList.append(jsonVal.toString());
            }
        }
    }
    QVERIFY(true == pkgIdList.contains("testPackage_invalid"));
}

void TestSDLMService::testSDLMInstallCrxPackage()
{
    qDebug()<<__FUNCTION__;
    ComCiscoVssSDLM_ServiceInterface sdlmInterface("com.cisco.vss.SDLM_Service","/com/cisco/vss/SDLM_Service",QDBusConnection::sessionBus(), this);
    QString cvtMsg = "{   \"Source\":       \"HTTP\",  \"ObjectContent\":        \"app-pkgInfo\",  \"Name\": \"QSampleApp1p0.crx\",         \"Version\":      \"1.0.0\",  \"Identifier\":   \"QSampleApp1p0\",     \"FileURI\":      \"http://10.225.83.27/app/QSampleApp1p0.crx\",         \"PlatformVersion\":      \"@@MH Core@ObjectVer@@@release@Jul 16 2015 14:17:13@\",  \"PackageAction\":        \"install\",      \"DownloadAction\":       \"non-critical\" }";
    sdlmInterface.processCVTMsg(cvtMsg);
    QThread::sleep(30);
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event = packageManager.version("QSampleApp1p0", "1.0.0");
    QVERIFY(true == event.isValid());
    CmafPackageVersionResponse resp(event);
    QVERIFY("true" == resp.result());
}

void TestSDLMService::testSDLMInstallInvalidCrxPackage()
{
    qDebug()<<__FUNCTION__;
    ComCiscoVssSDLM_ServiceInterface sdlmInterface("com.cisco.vss.SDLM_Service","/com/cisco/vss/SDLM_Service",QDBusConnection::sessionBus(), this);
    QString cvtMsg = "{   \"Source\":       \"HTTP\",  \"ObjectContent\":        \"app-pkgInfo\",  \"Name\": \"QSampleApp1p0_Invalid.crx\",         \"Version\":      \"2.0.0\",  \"Identifier\":   \"QSampleApp1p0_Invalid\",     \"FileURI\":      \"http://10.225.83.27/app/QSampleApp1p0_Invalid.crx\",         \"PlatformVersion\":      \"@@MH Core@ObjectVer@@@release@Jul 16 2015 14:17:13@\",  \"PackageAction\":        \"install\",      \"DownloadAction\":       \"non-critical\" }";
    sdlmInterface.processCVTMsg(cvtMsg);
    QThread::sleep(100);
    QStringList failedCVTList = sdlmInterface.getFailedCVTMessages();
    QStringList pkgIdList;
    foreach(QString failedCVT, failedCVTList)
    {
        qDebug()<<__FUNCTION__<<failedCVT;
        QJsonDocument jsonDoc = QJsonDocument::fromJson( failedCVT.toUtf8() );
        if ( jsonDoc.isObject() )
        {
            QJsonObject jsonObj = jsonDoc.object();
            QJsonValue jsonVal = jsonObj["packageId"];
            if ( jsonVal.isString() )
            {
                pkgIdList.append(jsonVal.toString());
            }
        }
    }
    QVERIFY(true == pkgIdList.contains("QSampleApp1p0_Invalid"));
}

void TestSDLMService::testSDLMDiagnostics()
{
    ComCiscoVssSDLM_ServiceInterface sdlmInterface("com.cisco.vss.SDLM_Service","/com/cisco/vss/SDLM_Service",QDBusConnection::sessionBus(), this);
    QStringList diagnostics = sdlmInterface.getSDLMServiceDiagnostics();
    QJsonObject jsonObj;
    QJsonArray jsonArray;
    for(int i=0; i<diagnostics.count(); i++)
    {
        QJsonDocument doc = QJsonDocument::fromJson(diagnostics[i].toUtf8());
        if(!doc.object().isEmpty())
        {
            if(i==0){ //diagnostics summary stats
                jsonObj.insert("Summary", doc.object());
            } else {
                jsonArray.append(doc.object());
            }
        }
    }
    jsonObj.insert("Packages", jsonArray);
    QJsonDocument jsondoc;
    jsondoc.setObject(jsonObj);
    qDebug().noquote()<<jsondoc.toJson(QJsonDocument::Indented);
}

void TestSDLMService::cleanupTestCase()
{
    CMAFInterface  packageManager(CMAFInterface::PackageManager);
    CmafEvent event;

    event = packageManager.uninstall("testPackage");
    event = packageManager.uninstall("QSampleApp1p0");
    QThread::sleep(10);
    QVERIFY(true == event.isValid());
    CmafInstallResponse resp(event);
    QVERIFY("success" == resp.status());

}


