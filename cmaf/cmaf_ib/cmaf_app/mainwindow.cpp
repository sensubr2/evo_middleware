/*
 * Copyright Synamedia, All rights reserved
 */

#include <iostream>
#include <QCoreApplication>
#include <QString>
#include <QDebug>
#include <QNetworkProxyFactory>
#include <QFileInfo>
#include <QPixmap>
#include <QUrl>

#if defined(QTWEBKIT_54) || defined(QTWEBKIT_48)
#include <QWebSecurityOrigin>
#endif

#include <QSettings>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QtGlobal>
#include <QDir>
#include <QDirIterator>
#include <errno.h>

#ifndef NO_DBUS_SUPPORT
#include "AppProxyManagerDBusInterface.h"
#include "CmafAppProxyManagerAdaptor.h"
#include "DataSourceManagerAdaptor.h"
#include "CmafServiceProxyManagerAdaptor.h"
#endif

#include "cmaf.h"
#include "UserInterfaceManager.h"
#include "PackageManager.h"
#include "IServiceManager.h"
#include "ibappproxyfactory.h"
#include "ibdataclusterserverfactory.h"
#include "ibserviceproxyfactory.h"
#include "defaultproxytype.h"
#include "webapppackageinstaller.h"
#include "IntentInfo.h"
#include "DataSourceInfo.h"
#include "PackageInfo.h"
#include "UserInterfaceInfo.h"
#include "manifestparser_2_0.h"
#include "networkproxyfactory.h"
#include "Intent.h"
#include "DataRequest.h"
#include "cmaflogger.h"
#include "ServiceProxyManager.h"
#include "proxystub.h"
#include "UnixSignalHandler.h"
#include "commonpath.h"
#include "dbuscommon.h"
#include "AppSeqService.h"
#include "PackageManagerConfig.h"
#include "CmafConfig.h"

#ifdef STB_PROFILE
#include <QCryptographicHash>
#endif

#ifdef SYSTEMD_ENABLED
#include "systemd/sd-daemon.h"
#endif

#ifdef ENABLE_CRASH_REPORTING
#include "crashlogger.h"
#endif

// CMAF_PREINSTALL_ROOT : path to cmaf build artifact
// CMAF_INSTALL_ROOT : path to installed CMAF from build artifact

#ifdef STB_PROFILE
static const QString CMAF_PREINSTALL_ROOT = "/NDS/cmaf";
static const QString CMAF_INSTALL_ROOT = "/mnt/flash/cmaf";
#else
static const QString CMAF_PREINSTALL_ROOT = ".";
static const QString CMAF_INSTALL_ROOT = "/tmp/";
#endif

#ifdef ENABLE_HDD_FS_EXTx
/* ext partition : packages are installed in HDD, delete them over boot cycle*/
static const QString CMAF_INSTALL_ROOT_HDD = "/mnt/db/cmaf";
#else
/* XTVfs partition : packages are installed to tmpfs, so not persisted */
static const QString CMAF_INSTALL_ROOT_HDD = "/tmp/cmaf/packages";
#endif
/* IMPORTANT: Below path needs to be in sync with PROGRAM_CMAF_PATH of commonpath.h in cmaf_core */
const QString PROGRAM_CMAF_PATH = "/tmp/cmaf/lib/";

#define DBUS_SESS_BUS_ADDR "DBUS_SESSION_BUS_ADDRESS"
#define DBUS_SESS_BUS_ADDR_FILE "/var/run/dbus/SessionBusAddress.txt"
#ifdef STB_PROFILE
#define WEB_APP_LOCAL_STORAGE_PATH "/mnt/flash/localStorage"
#else
#define WEB_APP_LOCAL_STORAGE_PATH "/tmp/localStorage"
#endif

using namespace cmaf;
using namespace cmaf_app;

static const QString DEFAULT_APPLICATION_NAME_KEY = "default_application_name";
static const QString DEFAULT_APPLICATION_PACKAGE_URL_KEY = "default_application_package_url";
static const QString ORGANISATION_NAME_KEY = "organisation_name";
static const QString ORGANISATION_DOMAIN_KEY = "organisation_domain";
static const QString APPLICATION_NAME_KEY = "application_name";
static const QString PACKAGE_DOWNLOAD_PATH_KEY = "package_download_path";
static const QString PACKAGE_INSTALL_PATH_KEY = "package_install_path";
static const QString PACKAGE_STORAGE_ROOT_KEY = "storage_root_flash";
static const QString PACKAGE_UNZIP_PATH_KEY = "package_unzip_path";
static const QString PACKAGE_EXTENSION_KEY = "package_extension";
static const QString MANIFEST_FILENAME_KEY = "manifest_file_name";

static const QString VALGRIND_ENABLE_KEY = "valgrind";
static const QString VALGRIND_COMMAND_KEY = "valgrind_cmd";
/* Network cache not enable if network_cache_path configured as empty */
static const QString NETWORK_CACHE_PATH_KEY = "network_cache_path";
static const QString NETWORK_POSTER_CACHE_MAX_SIZE_KEY = "network_cache_max_size";
static const QString NETWORK_DATA_CACHE_MAX_SIZE_KEY = "network_data_cache_max_size";
static const QString IS_POSTER_ALWAYS_FROM_CACHE_IN_OFFLINE = "isPosterAlwaysFromCacheInOffline";
static const QString LOCAL_APPS_URL = "local_apps_url";
static const QString MONITOR_FEATURE = "monitor";
static const QString MONITOR_INTERVAL = "interval";
static const QString MONITOR_MEMORY_THRESHOLD = "memory_threshold";
static const QString SERVICE_NEEDS_ROOT = "service_needs_root";
static const QString orig_buildid = CMAF_PREINSTALL_ROOT + "/buildid";
static const QString curr_buildid = CMAF_INSTALL_ROOT + "/buildid";
static const QString STORAGE_MODE = "storage_mode";
static QString STORAGE_ROOT_FLASH = CMAF_INSTALL_ROOT + "/flash";
static const QString STORAGE_ROOT_HDD = CMAF_INSTALL_ROOT_HDD;

void registerMetaTypes()
{
#ifdef WEBENGINE_ENABLED
    IbAppProxyFactory::registerMetaTypes();
#endif
    Cmaf::registerMetaTypes();
}

void updateProgramPath(PackageInfo& packageInfo, QString& path) {
    QString program = packageInfo.getProgram().trimmed();

    //make sure program property is set.
    if(!program.isEmpty())
    {
        packageInfo.setProgram(path + QFileInfo(program).fileName());
        qDebug() << packageInfo.getPackageId() << " : Updated program to : " << packageInfo.getProgram();
    }
}

void updatePluginPath(PackageInfo& packageInfo, QString& path) {
    QString plugin = packageInfo.getPlugin().trimmed();

    //make sure plugin property is set.
    if(!plugin.isEmpty())
    {
        packageInfo.setPlugin(path + QFileInfo(plugin).fileName());
        qDebug() << packageInfo.getPackageId() << " : Updated plugin to : " << packageInfo.getPlugin();
    }
}

void readPackageDir(QString dirPath, cmaf::Cmaf* myCmaf, const QString& installPath)
{
    #if 0
    bool updateLibPath = false;
    #endif
    bool defaultApp = false;
    QDir dir(dirPath);

    qDebug()<< "dirPath : " << dirPath;

    // Sort the folder by name
    dir.setSorting(QDir::Name);
    QFileInfoList files = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);

    qDebug()<< "File count:" << files.count();

    #if 0
    updateLibPath = !dirPath.startsWith(CMAF_PREINSTALL_ROOT);
    #endif

    defaultApp = dirPath.startsWith(CMAF_PREINSTALL_ROOT);
    QString libInstallPath = CMAF_PREINSTALL_ROOT + "/";

    foreach (const QFileInfo &fi, files) {
        qDebug() << "readPackageDir - File name: " << fi.fileName();
        // Gets the absolute file path
        QString path = fi.absoluteFilePath();

        path.append("/manifest.json");
        qDebug() << "path: " << path;
        QFile manifestFile(path);

        if (manifestFile.exists()) {
            //TODO : enable code after shared libs for an app are
            //       kept in the app install folder.
            #if 0
            if(updateLibPath)
                libInstallPath = fi.absoluteFilePath() + "/";
            #endif
            // Parse manifest
            if (manifestFile.open(QIODevice::ReadOnly)) {
                QString manifestString = manifestFile.readAll();
                manifestFile.close();

                PackageInfo packageInfo;
                if (ManifestParser::parseManifest(manifestString, packageInfo)) {
                    packageInfo.setInstallPath(installPath);
                    QString squash = packageInfo.getSquash();
                    if (!squash.isEmpty()) {
                        PackageManager *pkgMgr = PackageManager::getInstance();
                        if (pkgMgr) {
                            if(defaultApp) {
                                pkgMgr->setSquashFile(packageInfo, CMAF_PREINSTALL_ROOT);
                            } else {
                                pkgMgr->setSquashFile(packageInfo);
                            }
                        }
                    }
                    //currently updating program path for default app only.
                    if(defaultApp)
                    {
                        updateProgramPath(packageInfo, libInstallPath);
                        updatePluginPath(packageInfo, libInstallPath);
                    }
                    else
                    {
                        QString destLibrary = packageInfo.getProgram().trimmed();
                        if(!destLibrary.isEmpty())
                        {
                            QString srcLibrary = fi.absoluteFilePath() + "/"+ QFileInfo(destLibrary).fileName();
                            qDebug() << "copy " << srcLibrary << " to " << destLibrary;
                            if (!QFile(destLibrary).exists()) {
                                QFile::copy(srcLibrary, destLibrary);
                                QString syscmd = "chmod 755 " + destLibrary;
                                qDebug() << "Execute command: " << syscmd;
                                int ret = system(syscmd.toLatin1().constData());
                                qDebug() << syscmd << " returns: " << ret;
                            }
                        }

                        destLibrary = packageInfo.getPlugin().trimmed();
                        if(!destLibrary.isEmpty())
                        {
                            QString srcLibrary = fi.absoluteFilePath() + "/"+ QFileInfo(destLibrary).fileName();
                            qDebug() << "copy " << srcLibrary << " to " << destLibrary;
                            if (!QFile(destLibrary).exists()) {
                                QFile::copy(srcLibrary, destLibrary);
                            }
                        }
                    }

                    myCmaf->addPackageInfo(packageInfo);
                }
                else {
                    qWarning() << "unable to parse manifest " << path;
                }
            }
        }
    }
}

bool copyRecursively(QString sourceFolder, QString destFolder)
{
    bool success = false;
    QDir sourceDir(sourceFolder);

    qDebug() << "sourceFolder : " << sourceFolder;
    qDebug() << "destFolder : " << destFolder;
    if(!sourceDir.exists()){
        qDebug() << "source does not exist. sourceDir : " << sourceFolder;
        return false;
    }

    QDir destDir(destFolder);
    if(!destDir.exists()){
        qDebug() << "destFolder : " << destFolder;
        if(!destDir.mkpath(destFolder)){
            qDebug() << "failed to create dest dir : " << destFolder;
            return false;
        }
    }

    QStringList files = sourceDir.entryList(QDir::Files);
    for(int i = 0; i< files.count(); i++) {
        QString srcName = sourceDir.absolutePath() + QDir::separator() + files[i];
        QString destName = destDir.absolutePath() + QDir::separator() + files[i];
        success = QFile::copy(srcName, destName);
        if(!success){
            qDebug() << "file copy failed";
            return false;
        }
    }

    files.clear();
    files = sourceDir.entryList(QDir::AllDirs | QDir::NoDotAndDotDot);
    for(int i = 0; i< files.count(); i++)
    {
        QString srcName = sourceDir.absolutePath() + QDir::separator() + files[i];
        QString destName = destDir.absolutePath() + QDir::separator() + files[i];
        success = copyRecursively(srcName, destName);
        if(!success){
            qDebug() << "recursive dir copy failed.";
            return false;
        }
    }

    return true;
}

void checkDbusSetup()
{

    QByteArray dbusAddress = qgetenv(DBUS_SESS_BUS_ADDR);

    QString dbus_session_bus_address = QString(QLatin1String(dbusAddress));

    if( dbus_session_bus_address.isEmpty() || dbus_session_bus_address.isNull() ) {
        // A dbus session is not set... Search the file and set the env variable
        qDebug() << "Warning: DBUS_SESSION_BUS_ADDRESS IS NOT SET. GOT" << dbusAddress;
        QString dbusEnvVariable;
        QFile inputFile("/var/run/dbus/SessionbusAddress.txt");
        if (inputFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&inputFile);
            while ( !in.atEnd() ) {
                dbusEnvVariable = in.readLine();
            }
            inputFile.close();
        }
        else {
            qDebug() << "Error: Failed to find Dbus File";
        }

        qDebug() << "Read the path" << dbusEnvVariable << "from file";

        if (dbusEnvVariable.count() < 1) {
            qDebug() << "Dbus Session Bus Address file empty";
        }

        if (qputenv(DBUS_SESS_BUS_ADDR, dbusEnvVariable.toLatin1())) {
            qDebug() << "Failed to set Environment variable";
        }
    }
}

void copyDirectoryContent(const QString& fromDirAbsolutePath, const QString& toDirAbsolutePath)
{
    QDir pDir(fromDirAbsolutePath);
    QFileInfoList files = pDir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot);
    foreach(const QFileInfo &fi, files) {
        QFile::copy(fi.absoluteFilePath(), toDirAbsolutePath + fi.fileName());
    }
}

void copyDirectoryLibsContent(const QString& fromDirAbsolutePath, const QString& toDirAbsolutePath)
{
    QDir pDir(fromDirAbsolutePath);
    // cmaf only makes use of libs with .so.1 extension
    // @see commonpath.h PROGRAM_EXTENSION
    QStringList filter("lib*.so.1");
    QFileInfoList files = pDir.entryInfoList(filter, QDir::Files | QDir::NoDotAndDotDot);
    foreach (const QFileInfo &fi, files) {
        // Need not copy libcmaf.so.1. It is used by launcher & cmaf_app
        // both resides in '/NDS/cmaf'
        if (fi.fileName().compare("libcmaf.so.1")) {
            QFile::copy(fi.absoluteFilePath(), toDirAbsolutePath + fi.fileName());
        }
    }
}

// Copy squash files  : on first run of cmaf_app
//                      Or on ota upgrade (i,e buildid content mismatch)
void copyDirectorySquashContent(const QString& fromDirAbsolutePath, const QString& toDirAbsolutePath)
{
    QDir pDir(fromDirAbsolutePath);
    QStringList filter("*.sqsh");
    QFileInfoList files = pDir.entryInfoList(filter, QDir::Files | QDir::NoDotAndDotDot);
    foreach (const QFileInfo &fi, files) {
            QFile::copy(fi.absoluteFilePath(), toDirAbsolutePath + fi.fileName());
    }
}

bool createDirectory(const QString& absoluteDirPath)
{
    bool retval = true;
    QDir dir(absoluteDirPath);
    if (dir.exists() == false) {
        retval = dir.mkpath(absoluteDirPath);
    }
    if (retval == true) {
        QFile(absoluteDirPath).setPermissions(QFileDevice::ReadUser | QFileDevice::WriteUser |
        QFileDevice::ExeUser | QFileDevice::ReadGroup | QFileDevice::WriteGroup |
        QFileDevice::ExeGroup | QFileDevice::ReadOther | QFileDevice::ExeOther);
    }

    return retval;
}

bool checkLocalStoragePath()
{
    bool retval = true;
    QDir ls_dir(WEB_APP_LOCAL_STORAGE_PATH);
    if(ls_dir.exists() == false) {
        qDebug() << "cmaf_app is creating the local storage path " << WEB_APP_LOCAL_STORAGE_PATH;
        if (ls_dir.mkpath(WEB_APP_LOCAL_STORAGE_PATH) == false) {
            retval = false;
        }
    }
    else {
        qDebug() << "cmaf_app local storage path " << WEB_APP_LOCAL_STORAGE_PATH << " already exists";
    }
    return retval;
}

QString readFile(QString absoluteFilePath)
{
    QString contents;

    QFile file(absoluteFilePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Unable to read " << absoluteFilePath;
    }
    else {
        contents = file.readAll();
        qDebug() << "Read from absoluteFilePath: " << absoluteFilePath;
        file.close();
    }

    return contents;
}

bool writeFile(QString absoluteFilePath, QString contents)
{
    bool ret = false;

    QFile file(absoluteFilePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qDebug() << "Unable to create " << absoluteFilePath;
    }
    else {
        if (file.write(contents.toStdString().c_str()) > 0) {
            ret = true;
        }
        else {
            qDebug() << "Failed to write to " << absoluteFilePath;
        }
        file.close();
    }

    return ret;
}

void cleanDir(QString baseDir, QStringList filterOut = QStringList())
{
    QString dirContent;
    QDirIterator it(baseDir, (QDir::NoDotAndDotDot | QDir::AllDirs | QDir::Files));

    while (it.hasNext()) {
        it.next();
        dirContent = it.fileName();
        if (filterOut.contains(dirContent))
            continue;

        if (it.fileInfo().isDir()) {
            QDir(it.fileInfo().absoluteFilePath()).removeRecursively();
        } else {
            QFile::remove(it.fileInfo().absoluteFilePath());
        }
    }
}

int main(int argc, char *argv[])
{
    // Store the -platform argument
    for (int count = 0; (count+1) < argc; count++) {
        // Use the same platform arguments to start launcher processes
        if (!strcmp(argv[count], "-platform")) {
            ProxyStub::setPlatform(argv[count+1]);
        }
    }

    // App
    QCoreApplication a(argc, argv);
    installLogger(argc, argv);
    qMilestone() << "CMAF_APP starting";
#ifdef ENABLE_CRASH_REPORTING
    InstallSignal(CMAF_APP);
#else
    UnixSignalHandler::setup_unix_signal_handlers();
    UnixSignalHandler ushandler(NULL);
    ushandler.setTermSignalApp(&a);
#endif
#ifdef Q_OS_MAC
  qputenv("cmaf_js_path", "../../../js");
#else
  qputenv("cmaf_js_path", "./js");
#endif  // Q_OS_MAC
    checkLocalStoragePath();
    registerMetaTypes();

    // Definitions
    cmaf::Cmaf *myCmaf;
    UserInterfaceManager *appProxyManager;
    QVariantMap configJSON;

    // Read config file
    QString configPath;

#ifdef Q_OS_MAC
//The configuration path is checked
    configPath = QString("../../../config.json");
#elif defined(STB_PROFILE) && !defined(IB_PROFILE)
    QString checkPath = CMAF_INSTALL_ROOT;
    QFileInfo cfi(checkPath);
    if (!cfi.exists()) {
        QDir cpath(checkPath);
        bool ret = cpath.mkpath(checkPath);
        if (ret) {
            qDebug() << "Directory creation succeeded!";
        }
        else {
            qDebug() << "Directory creation failed!";
            return false;
        }
    }
    configPath = COMMON_PATH::CONFIG_CMAF_PATH;
    QFile::copy(COMMON_PATH::CONFIG_SYSTEM_PATH, configPath);
#else
    configPath = "config.json";
#endif  // Q_OS_MAC

    QFile configFile(configPath);
    if (!configFile.open(QIODevice::ReadOnly)) {
        qDebug() << "Unable to read config file. Exiting...";
        return false;
    }

    QString configSettings = configFile.readAll();
    configFile.close();

    QJsonParseError err;
    QJsonDocument configDoc = QJsonDocument::fromJson(configSettings.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        qDebug() << "Unable to parse config file. Exiting...";
        return 1;
    }

    configJSON = configDoc.object().toVariantMap();

    // Check if Package installation root is configured. If configured, change the STORAGE_ROOT_FLASH
    QString package_storage_root = configJSON.value(PACKAGE_STORAGE_ROOT_KEY).toString();
    if (!package_storage_root.isEmpty()) {
        qDebug() << "Updating the package installation root to " << package_storage_root;
        STORAGE_ROOT_FLASH = package_storage_root;
    }

    // Init proxystub
    QStringList stringList = configJSON.value(SERVICE_NEEDS_ROOT).toStringList();
    Cmaf::getInstance()->setRootAccessFor(stringList);

    // Resolve Relative Path to Absolute path based on the platform
    QString packageDownloadPath = configJSON.value(PACKAGE_DOWNLOAD_PATH_KEY).toString();
    QString packageUnzipPath = configJSON.value(PACKAGE_UNZIP_PATH_KEY).toString();
    QString storageMode = configJSON.value(STORAGE_MODE).toString();

    if (storageMode.isEmpty()) {
        qDebug() << "storageMode is not set in config.json, setting defaulting to flash";
        storageMode = QString(CMAF_STORAGEMODE_FLASH);
    }

    QString packageInstallPath = configJSON.value(PACKAGE_INSTALL_PATH_KEY).toString();
    PackageManagerConfig packageMgrCfg(storageMode);

    if (CMAF_STORAGEMODE_MIXED == storageMode) {
        packageMgrCfg.addStorageRoot(CMAF_STORAGEMODE_FLASH, STORAGE_ROOT_FLASH);
        packageMgrCfg.addStorageRoot(CMAF_STORAGEMODE_HDD, STORAGE_ROOT_HDD);
        // Packages installed in hdd has to be verified for signature over every boot
        // If HDD fs type is ext2, packages are installed to hdd
        //      delete these packages so that they are re-installed on every boot cycles
        // If HDD fs type is XTVfs, packages are installed to tmpfs
        //      they are not persisted, so need not delete
#ifdef ENABLE_HDD_FS_EXTx
        cleanDir(STORAGE_ROOT_HDD);
#endif
    } else if (CMAF_STORAGEMODE_HDD == storageMode) {
        packageMgrCfg.addStorageRoot(storageMode, STORAGE_ROOT_HDD);
#ifdef ENABLE_HDD_FS_EXTx
        cleanDir(STORAGE_ROOT_HDD);
#endif
    } else {
        packageMgrCfg.addStorageRoot(storageMode, STORAGE_ROOT_FLASH);
    }

    packageMgrCfg.setPackageDownloadPath(packageDownloadPath);
    packageMgrCfg.setPackageUnzipPath(packageUnzipPath);

    QStringList packageFolders = packageInstallPath.split(':', QString::SkipEmptyParts);

    packageMgrCfg.setPackageInstallFolders(packageFolders);

    if (packageFolders.count() >= PackageManagerConfig::FolderTypeMax) {
        packageMgrCfg.setPersistAppsOverBuildIdChanage(true);
    }

    if (!packageMgrCfg.isValidConfig()) {
        qDebug() << "Invalid packageManagerConfig exiting cmaf_app";
        return false;
    }

    // check if we have external app
    QString externalApp =
            packageFolders.count() >= PackageManagerConfig::FolderTypeMax ?
                                      packageFolders.at(PackageManagerConfig::FolderTypePersisted) :
                                      QString();


    // Clean old cmaf folder if buildId file changed
    bool isBuildId = false;
    QString appSeqTemplate;
    QString origBuildData = readFile(orig_buildid);
    QString currBuildData = readFile(curr_buildid);

    if (currBuildData.isEmpty() == true) {
        // Cache the current AppSeq template
        appSeqTemplate = readFile(APP_SEQ_TEMPLATE_URL);
        qDebug() << "No buildid file";
        isBuildId = true;
    }
    else {  // use md5 to determine if the builds are different
        QCryptographicHash md5Orig(QCryptographicHash::Md5);
        md5Orig.addData(origBuildData.toUtf8());
        qDebug() << "Original md5: " << md5Orig.result().toHex();

        QCryptographicHash md5Curr(QCryptographicHash::Md5);
        md5Curr.addData(currBuildData.toUtf8());
        qDebug() << "Current md5: " << md5Curr.result().toHex();

        if (md5Orig.result().toHex() != md5Curr.result().toHex()) {
            qDebug() << "New buildid file";
            isBuildId = true;
        }
    }

    // Preserve the previous AppSeq template
    if (!appSeqTemplate.isEmpty()) {
        qDebug() << "Preserving current appseqtemplate.json";
        writeFile(QString(APP_SEQ_TEMPLATE_URL+".prev"), appSeqTemplate);
    }

    qDebug() << "isBuildId new/changed: " << isBuildId;

    createDirectory(CMAF_INSTALL_ROOT);

    if (isBuildId == true) {
        qDebug() <<" Deleting " << CMAF_INSTALL_ROOT << " folder";

        cleanDir(CMAF_INSTALL_ROOT,
                 QStringList() << CMAF_STORAGEMODE_FLASH << CMAF_STORAGEMODE_HDD);

        // copy appseqtemplate.json from
        // cmaf_core/appseqservice/appseqtemplate.json to /mnt/flash/cmaf

        // Copy appseqtemplate.json from /usr/ouxf/cmaf to /mnt/flash/cmaf (will not
        // overwrite if file already exists)
        // And chown it to cmaf/cmaf so AppSeqService can update it
        bool ok = QFile::copy(CMAF_PREINSTALL_ROOT + "/tmp/cmaf/appseqtemplate.json",
                    CMAF_INSTALL_ROOT + "/appseqtemplate.json");
        qDebug() << "appseqtemplate.json copy status " << ok;

        qDebug() << "Copy buildid file from " << CMAF_PREINSTALL_ROOT << " to " << CMAF_INSTALL_ROOT;
        ok = QFile::copy(CMAF_PREINSTALL_ROOT+"/buildid", CMAF_INSTALL_ROOT+"/buildid");
        qDebug() << "buildid copy status " << ok;
    }
#ifdef ENABLE_HDD_FS_EXTx
    createDirectory(CMAF_INSTALL_ROOT_HDD);
#endif
    /*The squash directory needs to be created every bootup, since the hdd packages removed on bootup */
    createDirectory(CMAF_INSTALL_ROOT_HDD + "/squash/");
    createDirectory(CMAF_INSTALL_ROOT + "/flash/");
    createDirectory(STORAGE_ROOT_FLASH + "/squash/");
    createDirectory(PROGRAM_CMAF_PATH);

    // Init systemd manager
    if (configJSON.value("systemd_useSystemd").toString() == "true") {
        if (isBuildId == true) {
            QFile::copy(CMAF_PREINSTALL_ROOT + "/tmp/cmaf/unittemplate_core.json",
                        CMAF_INSTALL_ROOT + "/unittemplate_core.json");
            QFile::copy(CMAF_PREINSTALL_ROOT + "/tmp/cmaf/unittemplate_external.json",
                        CMAF_INSTALL_ROOT + "/unittemplate_external.json");
        }
        Cmaf::getInstance()->getSystemdManager()->setConfigPath("/tmp/cmaf/systemd_services/");
        Cmaf::getInstance()->getSystemdManager()->init(true);
    } else {
        Cmaf::getInstance()->getSystemdManager()->init(false);
    }

    // Create an instance of cmaf
    myCmaf = Cmaf::getInstance();

    CmafConfig cmafConfig;
    cmafConfig.setManifestFileName(configJSON.value(MANIFEST_FILENAME_KEY).toString());
    cmafConfig.setPackageExtension(configJSON.value(PACKAGE_EXTENSION_KEY).toString());
    cmafConfig.setAppsLocalUrl(configJSON.value(LOCAL_APPS_URL).toString());
    cmafConfig.setNetworkCachePath(configJSON.value(NETWORK_CACHE_PATH_KEY).toString());
    qint32 cacheSize = (configJSON.value(NETWORK_POSTER_CACHE_MAX_SIZE_KEY).toInt());
    qint32 dataCacheMaxSize = (configJSON.value(NETWORK_DATA_CACHE_MAX_SIZE_KEY).toInt());
    bool  isPosterAlwaysFromCacheInOffline = (configJSON.value(IS_POSTER_ALWAYS_FROM_CACHE_IN_OFFLINE).toBool());
    cmafConfig.setCacheMaxSize(cacheSize);
    cmafConfig.setDataCacheMaxSize(dataCacheMaxSize);
    cmafConfig.setIsPosterAlwaysFromCacheInOffline(isPosterAlwaysFromCacheInOffline);
    QStringList applist = configJSON.value(VALGRIND_ENABLE_KEY).toStringList();
    cmafConfig.setValgrindEnabledAppList(applist);
    QString valgrindCmd = configJSON.value(VALGRIND_COMMAND_KEY).toString();
    cmafConfig.setValgrindCmd(valgrindCmd);

    bool status = myCmaf->setupCmaf(&packageMgrCfg,
                      &cmafConfig,
                      new IbAppProxyFactory(),
                      new IbDataClusterServerFactory(),
                      new IbServiceProxyFactory(),
                      NULL);

    if (!status) {
        qDebug() << "setupCmaf failed, exiting cmaf_app";
        return 3;
    }

    appProxyManager = myCmaf->userInterfaceManager();

    //Code to loop through the packages directory and add them.
    QString manifestPath;
#ifdef Q_OS_MAC
    manifestPath = QString("../../../packages");
#elif STB_PROFILE
    manifestPath = QString(CMAF_PREINSTALL_ROOT + "/packages/");
#else
    manifestPath = "packages";
#endif // Q_OS_MAC

    //Recursively read all the manifest files from packages directory
    readPackageDir(manifestPath, myCmaf, manifestPath);
    QString extPath = packageMgrCfg.getPackageInstallPath("flash");
    readPackageDir(extPath, myCmaf, extPath);
    extPath = packageMgrCfg.getPackageInstallPath("hdd");
    readPackageDir(extPath, myCmaf, extPath);

   Cmaf::getInstance()->getSystemdManager()->reloadSystemdDaemon();

    //Read the configs for performance monitor
    if (configJSON.contains(MONITOR_FEATURE)) {
        // Check for time interval
        QVariantMap monitor = configJSON.value(MONITOR_FEATURE).toMap();
        int timeInterval = monitor.value(MONITOR_INTERVAL).toInt();
        int memoryThreshold = monitor.value(MONITOR_MEMORY_THRESHOLD).toInt();

        //Invoke the manager with these configurations
        myCmaf->startPerformanceMonitoring(timeInterval, memoryThreshold);
   }

#ifndef NO_DBUS_SUPPORT

#ifdef STB_PROFILE
    checkDbusSetup();
#endif
    QDBusConnection connection = QDBusConnection::sessionBus();

    if (!QDBusConnection::sessionBus().isConnected()) {
        qDebug() << qPrintable(QDBusConnection::sessionBus().lastError().message());
    }

    // Register AppProxyManager on DBus
    new CmafAppProxyManagerAdaptor(appProxyManager);
    if (  !connection.registerService("com.cisco.cmaf.appproxymanager")
       || !connection.registerObject(DBUS_COMMON::UI_MANAGER_PATH, appProxyManager)) {
        qCritical() << "Cannot register service or object for AppProxyManager";
    }

    // Provide the AppProxyManager DBus interface to CMAF
    Cmaf::setUiManagerInterface(new AppProxyManagerDBusInterface());

    // Register DataSourceManager on DBus
    DataSourceManager* dataSourceManager = myCmaf->dataSourceManager();
    new DataSourceManagerAdaptor(dataSourceManager);
    if (  !connection.registerService("com.cisco.cmaf.cmafdatasourcemanager")
       || !connection.registerObject("/datasourcemanager", dataSourceManager)) {
        qCritical() << "Cannot register service or object for DataSourceManager";
    }

    //Register ServiceproxyManager Dbus Interface to CMAF
    ServiceProxyManager *svcmanager = myCmaf->serviceManager();
    new CmafServiceProxyManagerAdaptor(svcmanager);
    if (  !connection.registerService("com.cisco.cmaf.serviceproxymanager")
       || !connection.registerObject("/serviceproxymanager", svcmanager)) {
        qCritical() << "Cannot register service or object for ServiceProxyManager";
    }

    //Start the PackageManager service and the AppSeqService
    svcmanager->start(DBUS_COMMON::PACKAGE_MANAGER_SERVICE_ID);
    svcmanager->start("AppSeqService/AppSeqService");

#endif

  //  --- BEGIN DEFAULT_APP SECTION ---
  /**
   * Below section demonstrated how to download the default app, check for
   * first-install scenario, and launch
   *
   **/

    // 1. Read the default app. name and url from the config file
    QString defaultApplicationName = configJSON.value(DEFAULT_APPLICATION_NAME_KEY).toString();

    // 2. Lastly, Set the default proxy to that specified in the config file and
    // launch as shown below.

    // If config file specified the packageId (Ex. com.cisco.bsa) as default app,
    // then we retrieve the default proxy's canonical Id
    QString defaultProxyCanonicalId = appProxyManager->getDefaultProxyCanonicalId(defaultApplicationName);
    if (defaultProxyCanonicalId.isEmpty()) {
        // handles the case where the config file specified the full canonical proxy Id.
        // Ex. com.cisco.bsa/UnitywebAppProxy
        defaultProxyCanonicalId = defaultApplicationName;
    }
    appProxyManager->setDefaultProxy(defaultProxyCanonicalId);

   qDebug() << "defaultProxyId:" << defaultProxyCanonicalId << "wait for AppSequencer to launch";

    // --- END DEFAULT_APP SECTION ---

    QNetworkProxyFactory::setApplicationProxyFactory(new NetworkProxyFactory);

#if defined(QTWEBKIT_54) || defined(QTWEBKIT_48)
    QWebSecurityOrigin::addLocalScheme("http");
    QWebSecurityOrigin::addLocalScheme("https");
#endif

#ifdef SYSTEMD_ENABLED
    // change cmaf systemd service to type "notify" instead of "simple"
    // so systemd knows when cmaf really starts successfully
    qMilestone() << "sd_notify READY=1";
    sd_notify(0, "READY=1");
#endif

    int returnCode = a.exec();

    delete myCmaf;

    qDebug() << "cmaf_app main() return " <<returnCode;
    uninstallLogger();
    return returnCode;
}
