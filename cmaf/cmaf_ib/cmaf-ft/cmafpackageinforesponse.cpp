/** JSON parsing of packageInfo response received from CMAF
 */
#include "cmafevent.h"
#include "cmafpackageinforesponse.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QJsonArray>

CmafPackageInfoResponse::CmafPackageInfoResponse(CmafEvent event)
{
    QJsonDocument jsonResponse = QJsonDocument::fromJson(event.response().toUtf8());
    QJsonObject jsonObject = jsonResponse.object();
    m_map = jsonObject.toVariantMap();
}

QString CmafPackageInfoResponse::packageId()
{
    return m_map.value("packageId").toString();
}

QString CmafPackageInfoResponse::PackageVersion()
{
    return m_map.value("packageVersion").toString();
}

QString CmafPackageInfoResponse::PackageName()
{
    return m_map.value("packageName").toString();
}

QString CmafPackageInfoResponse::errorMessage()
{
    QVariantMap error = m_map.value("error").toMap();
    return error.value("message").toString();
}

QString CmafPackageInfoResponse::status()
{
    return m_map.value("status").toString();
}

bool CmafPackageInfoResponse::isAppInFocus(const QString &userInterfaceId) const
{
    QVariantMap payloadMap = m_map.value("payload").toMap();
    QVariantList uiList  = payloadMap.value("uiList").toList();

    foreach(QVariant uiListElement, uiList) {
        QVariantMap uilistMap = uiListElement.toMap();
        QString id = uilistMap.value("id").toString();
        QString status = uilistMap.value("status").toString();
        qDebug()<<"uiList element id: "<<id;
        qDebug()<<"uiList element status: "<<status;
        if( id == userInterfaceId && status == "STARTED"){
            qDebug()<<" The UI is started ";
            return true;
        }
    }

    return false;
}
