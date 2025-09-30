/**
 * The Class CMAFInterface conatins all the meathods that interacts with CMAF.
 * The meathods generate json message and send them over Dbus to CMAF and receives
 * json message back from cmaf which is received by the meathods through CmafEvent.
 */

#ifndef CMAFAPPINTERFACE_H
#define CMAFAPPINTERFACE_H

#include <QObject>
#include <QVariant>
#include <QString>
#include <QEventLoop>
#include "util.h"
#include "cmafevent.h"

class CMAFInterface : public QObject
{
    Q_OBJECT
public:
    enum IType {
        AppProxyManager,
        PackageManager,
        ServiceProxyManager
    };
    CMAFInterface(IType type, QObject *parent = 0);
    ~CMAFInterface();
    bool start(QString package_id);
    bool destroy(QString canonicalId);
    CmafEvent install(QString package_path);
    CmafEvent version(QString package_Id, QString package_Version);
    CmafEvent packageInformation(QString package_Id);
    CmafEvent uninstall(QString package_Id);
    CmafEvent packageList();
    bool isValid();
private:
    QString m_dest;
    QString m_path;
    QString m_interface;
    CmafEvent m_event;
    QEventLoop *m_loop;

    void endWait();
    void startWait();
    QString installJString(QString package_path);
    QString generatePackageVersion(QString package_Id, QString package_Version);
    QString generatePackageInformation(QString package_Id);
    QString generatePackageList();
    QString uninstallJString(QString package_Id);

public slots:
    void processCmafEvent(CmafEvent event);
};

#endif // CMAFAPPINTERFACE_H
