#include "cmaflistener.h"
#include "cmaf_interface.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QDebug>
#include <QTest>

// this service name is hardcode in CMAF as authorized
const QString testServiceName = "com.cisco.vss.TestService";
const QString test_dbus_object_path = "/com/cisco/vss/TestService";

// Used to Switch between required services to be tested.
CMAFInterface::CMAFInterface(CMAFInterface::IType type, QObject *parent)
{
    switch (type) {
    case CMAFInterface::AppProxyManager:
        m_dest = "com.cisco.cmaf.appproxymanager";
        m_path = "/appproxymanager";
        m_interface = "com.cisco.cmaf.appproxymanager";
        break;
    case CMAFInterface::PackageManager:
        m_dest = "com.cisco.vss.packageManager";
        m_path = "/com/cisco/vss/packageManager";
        m_interface = "com.cisco.vss";
        break;
    case CMAFInterface::ServiceProxyManager:
        m_dest = "com.cisco.cmaf.serviceproxymanager";
        m_path = "/serviceproxymanager";
        m_interface = "com.cisco.cmaf.serviceproxymanager";
    default:
        break;
    }
    m_loop = 0;
    connect(CmafListener::getInstance(), SIGNAL(onCmafEvent(CmafEvent)), this,
            SLOT(processCmafEvent(CmafEvent)));
}

CMAFInterface::~CMAFInterface()
{
    if(m_loop)
        m_loop->deleteLater();
}

// json string formatted to install package path
QString CMAFInterface::installJString(QString package_path)
{
    QJsonObject install_info;
    install_info.insert("what", "install");
    install_info.insert("clientContext", package_path);
    QJsonObject package;
    package.insert("url", package_path);
    install_info.insert("params", package);

    QJsonDocument doc(install_info);
    QString jstring(doc.toJson(QJsonDocument::Compact));

    return jstring;
}

// json string formatted to uninstall package path
QString CMAFInterface::uninstallJString(QString package_Id)
{
    QJsonObject uninstall_info;
    uninstall_info.insert("what", "uninstall");
    QJsonObject packageID;
    packageID.insert("packageId", package_Id);
    uninstall_info.insert("params", packageID);

    QJsonDocument uninstalldoc(uninstall_info);
    QString json_string(uninstalldoc.toJson(QJsonDocument::Compact));

    return json_string;
}

//json string formatted to check the package version
QString CMAFInterface::generatePackageVersion(QString package_Id, QString package_Version)
{
    QJsonObject version_info;
    version_info.insert("what", "checkVersion");
    QJsonObject package_information;
    package_information.insert("packageId", package_Id);
    package_information.insert("packageVersion", package_Version);
    version_info.insert("params", package_information);

    QJsonDocument configDoc(version_info);
    QString jsonString(configDoc.toJson(QJsonDocument::Compact));
    return jsonString;
}

//json string formatted to check the package List
QString CMAFInterface::generatePackageList()
{
    QJsonObject package_info;
    package_info.insert("what", "list");
    QJsonDocument packageDoc(package_info);
    QString jsonString(packageDoc.toJson(QJsonDocument::Compact));
    return jsonString;
}

//json string formatted to check the package Information
QString CMAFInterface::generatePackageInformation(QString package_Id)
{
    QJsonObject package_in;
    package_in.insert("what", "getInfo");
    QJsonObject id_info;
    id_info.insert("packageId", package_Id);
    package_in.insert("params", id_info);

    QJsonDocument packageDoc(package_in);
    QString jsonString(packageDoc.toJson(QJsonDocument::Compact));
    return jsonString;
}

//holds the CmafEvent in a variable.
void CMAFInterface::processCmafEvent(CmafEvent event)
{
    m_event = event;
    endWait();
}

//loop to end wait time .
void CMAFInterface::endWait()
{
    if (m_loop != 0) {
        m_loop->quit();
    }
}

//loop to wait for the CMAF to respond since CMAF has a timer implimented to response back.
void CMAFInterface::startWait()
{
    if (m_loop == 0) {
        m_loop = new QEventLoop(this);
        m_loop->exec();
    } else if(!m_loop->isRunning()){
        m_loop->exec();
        qDebug() << "reusing the loop";
    } else{
        qDebug() << "Wait loop did not end, I will not start new wait loop";
    }
}

//meathod to send json message over dbus to test packageinstall.
CmafEvent CMAFInterface::install(QString package_path)
{
    QString jstring = installJString(package_path);

    QList<QVariant> cmaf_args;
    cmaf_args.append("type");
    cmaf_args.append(testServiceName);
    cmaf_args.append("cmd.packageManager");
    cmaf_args.append(jstring);

    bool ok = Util::dbus_send(m_dest, m_path, m_interface, "receive", cmaf_args);

    if(ok == true)
    {
    startWait();
    }

    m_event.setValid(ok);

    return m_event;
}

//meathod to send json message over dbus to test uninstall.
CmafEvent CMAFInterface::uninstall(QString package_Id)
{
    QString jsonString = uninstallJString(package_Id);

    QList<QVariant> cmaf_args;
    cmaf_args.append("type");
    cmaf_args.append(testServiceName);
    cmaf_args.append("cmd.packageManager");
    cmaf_args.append(jsonString);

    bool ok = Util::dbus_send(m_dest, m_path, m_interface, "receive", cmaf_args);

    if(ok == true)
    {
    startWait();
    }

    m_event.setValid(ok);

    return m_event;
}

//meathod to send json message over dbus to test packageVersion.
CmafEvent CMAFInterface::version(QString package_Id, QString package_Version)
{
    QString jsonString_ver = generatePackageVersion(package_Id, package_Version);

    QList<QVariant> cmaf_args;
    cmaf_args.append("type");
    cmaf_args.append(testServiceName);
    cmaf_args.append("cmd.packageManager");
    cmaf_args.append(jsonString_ver);

    bool ok = Util::dbus_send(m_dest, m_path, m_interface, "receive", cmaf_args);

    if(ok == true)
    {
    startWait();
    }

    m_event.setValid(ok);

    return m_event;
}

//meathod to send json message over dbus to test packageInformation.
CmafEvent CMAFInterface::packageInformation(QString package_Id)
{
    QString jsonString_Info = generatePackageInformation(package_Id);

    QList<QVariant> cmaf_args;
    cmaf_args.append("type");
    cmaf_args.append(testServiceName);
    cmaf_args.append("cmd.packageManager");
    cmaf_args.append(jsonString_Info);

    bool ok = Util::dbus_send(m_dest, m_path, m_interface, "receive", cmaf_args);

    if(ok == true)
    {
    startWait();
    }

    m_event.setValid(ok);

    return m_event;
}

//meathod to send json message over dbus to test packageList.
CmafEvent CMAFInterface::packageList()
{
    QString jsonString_List = generatePackageList();

    QList<QVariant> cmaf_args;
    cmaf_args.append("type");
    cmaf_args.append(testServiceName);
    cmaf_args.append("cmd.packageManager");
    cmaf_args.append(jsonString_List);

    bool ok = Util::dbus_send(m_dest, m_path, m_interface, "receive", cmaf_args);

    if(ok == true)
    {
    startWait();
    }

    m_event.setValid(ok);

    return m_event;
}

//meathod to start the service.
bool CMAFInterface::start(QString package_id)
{
    QList<QVariant> cmaf_args;
    cmaf_args.append(package_id);
    return Util::dbus_send(m_dest, m_path, m_interface, "start", cmaf_args);
}

//meathod to destroy the service.
bool CMAFInterface::destroy(QString canonicalId)
{
    QList<QVariant> cmaf_args;
    cmaf_args.append(canonicalId);
    return Util::dbus_send(m_dest, m_path, m_interface, "destroy", cmaf_args);
}
bool CMAFInterface::isValid()
{
    if(m_interface.isEmpty()) {
        return false;
    }
    else {
        return true;
    }
}
