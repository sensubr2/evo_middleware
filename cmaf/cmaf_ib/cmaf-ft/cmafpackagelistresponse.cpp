/** JSON parsing of packagelist response received from CMAF
 */
#include "cmafevent.h"
#include "cmafpackagelistresponse.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QJsonArray>

CmafPackageListResponse::CmafPackageListResponse(CmafEvent event)
{
    QJsonDocument jsonResponse = QJsonDocument::fromJson(event.response().toUtf8());
    QJsonObject jsonObject = jsonResponse.object();

    m_map = jsonObject.toVariantMap();
}

QString CmafPackageListResponse::count()
{
    QVariantMap payload = m_map.value("payload").toMap();
    return payload.value("count").toString();
}

QStringList CmafPackageListResponse::packagelist()
{
    QStringList packageIds;
    if(m_map.contains("payload"))
    {
        QVariant payload =m_map.value("payload");
        qDebug() << payload;

        QVariantList packageList = payload.toMap().value("packageList").toList();

       foreach(QVariant package,packageList)
       {
           QVariantMap list = package.toMap();
           if(list.contains("packageId"))
           {
               QString pid = list.value("packageId").toString();
               qDebug () << pid;
               packageIds << pid;
           }

        }
    }
    return packageIds;
}
