#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>

#include "cmaf/Context.h"
#include "cmaf/IServiceManager.h"
#include "cmaf/ServiceClient.h"
#include "cmaf/Service.h"
#include "DownloadProgressDefines.h"
#include "DownloadProgressApp.h"

using namespace DownloadProgress;

DownloadProgressApp::DownloadProgressApp()
                    :cmaf::UserInterface(),
                     m_interface(NULL),
                     m_DownloadTimer(NULL),
                     m_DownloadProgressView(NULL)
{
}

DownloadProgressApp::~DownloadProgressApp()
{
}

cmaf::View* DownloadProgressApp::buildView()
{
    qDebug() << "buildView";
    if (!m_DownloadProgressView) {
        m_DownloadProgressView = new DownloadProgressView();
    }
    return m_DownloadProgressView;
}

void DownloadProgressApp::onCreate()
{
    qDebug() << "onCreate";

    UserInterface::onCreate();
    m_interface = new ComCiscoVssSDLM_ServiceInterface("com.cisco.vss.SDLM_Service","/com/cisco/vss/SDLM_Service",QDBusConnection::sessionBus(), this);
    m_DownloadTimer = new QTimer(this);
    connect(m_DownloadTimer, SIGNAL(timeout()), this, SLOT(getDownloadProgressSlot()),Qt::QueuedConnection);
    connect(m_interface, SIGNAL(notifyDownloadStatusChanged(const QString &, int )),this,SLOT(notifyDownloadStatusChangedSlot(const QString &, int )));
}

void DownloadProgressApp::onStart()
{
    qDebug() << "onStart";
    UserInterface::onStart();

    m_DownloadTimer->start(GET_DOWNLOAD_PERCENTAGE_FREQUENCY);
}

void DownloadProgressApp::onStop()
{
    qDebug() << "DownloadProgressApp::onStop() " ;
    UserInterface::onStop();

    if(m_DownloadTimer->isActive())
    {
        m_DownloadTimer->stop();
    }

    qDebug() << "DownloadProgressApp::onStop() end";
}

void DownloadProgressApp::onDestroy()
{
    qDebug() << Q_FUNC_INFO << "Destroying progressview app";

    disconnect(m_DownloadTimer, SIGNAL(timeout()), this, SLOT(getDownloadProgressSlot()));
    disconnect(m_interface, SIGNAL(notifyDownloadStatusChanged(const QString &, int )),this,SLOT(notifyDownloadStatusChangedSlot(const QString &, int )));
    UserInterface::onDestroy();
}

void DownloadProgressApp::getDownloadProgressSlot()
{
    if(m_DownloadTimer->isActive() == true && m_interface !=NULL)
    {
        QString packageId;
        qint8 downloadPercent;
        QString downloadString = m_interface->getDownloadPercentage();

        parsePackageInfo(downloadString, packageId, downloadPercent);
        qDebug()<<Q_FUNC_INFO<<" updating UI for "<<packageId<<" with "<<downloadPercent;

        if( packageId.isEmpty() == false && m_DownloadProgressView != NULL )
        {
            m_DownloadProgressView->updateProgress(packageId + DOWNLOAD_SERVICE_IN_PROGRESS, downloadPercent);
        }
    }
}

void DownloadProgressApp::parsePackageInfo(const QString &packageInfo, QString &packageId, qint8 &downloadPercent)
{
    QJsonDocument jsonResponse = QJsonDocument::fromJson(packageInfo.toUtf8());
    QJsonObject jsonObject = jsonResponse.object();

    packageId = jsonObject.value("packageId").toString();
    downloadPercent = jsonObject.value("downloadPercent").toInt();

    qDebug() <<Q_FUNC_INFO<< "PackageId: "<<packageId << " downloadPercent "<< downloadPercent;
}

void DownloadProgressApp::notifyDownloadStatusChangedSlot(const QString &packageId, int status)
{
    QString currentPackageId = packageId.split('.')[0];
    qDebug() << Q_FUNC_INFO << "PackageId: "<<currentPackageId<< " downloadStatus "<< status;

    if(status == DownloadProgress::CRITICAL_SERVICE_DOWNLOAD_STARTED)
    {
        qDebug()<<Q_FUNC_INFO<<" updating UI for "<<packageId<<" with 100 and starting timer";
        m_DownloadTimer->start(GET_DOWNLOAD_PERCENTAGE_FREQUENCY);
        m_DownloadProgressView->updateProgress(currentPackageId + DOWNLOAD_SERVICE_STARTED, 0);
    }

    if(status == DownloadProgress::CRITICAL_SERVICE_DOWNLOAD_SUCCESS)
    {
        qDebug()<<Q_FUNC_INFO<<" updating UI for "<<packageId<<" with 100 and stopping timer";
        if(m_DownloadTimer->isActive())
            m_DownloadTimer->stop();
        m_DownloadProgressView->updateProgress(currentPackageId + DOWNLOAD_SERVICE_COMPLETED, 100);
    }

    if(status == DownloadProgress::CRITICAL_SERVICE_DOWNLOAD_FAILED)
    {
        m_DownloadProgressView->updateProgress(currentPackageId + DOWNLOAD_SERVICE_FAILED, 0);
    }

    if(status == DownloadProgress::CRITICAL_SERVICE_DOWNLOAD_TIMEOUT)
    {
        m_DownloadProgressView->updateProgress(currentPackageId + DOWNLOAD_SERVICE_TIMED_OUT, 0);
    }
}

