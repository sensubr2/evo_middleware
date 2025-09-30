/** JSON parsing of response received from CMAF used to test package version,
 *  package install and uninstall
 */

#include "cmafpackageversionresponse.h"
#include "cmafevent.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>

CmafPackageVersionResponse::CmafPackageVersionResponse(CmafEvent event)
{
    QJsonDocument jsonResponse = QJsonDocument::fromJson(event.response().toUtf8());
    QJsonObject jsonObject = jsonResponse.object();

    m_map = jsonObject.toVariantMap();
}

QString CmafPackageVersionResponse::result()
{
    QVariantMap payloadMap = m_map.value("payload").toMap();
    return payloadMap.value("result").toString();
}

QString CmafPackageVersionResponse::getErrorMessage()
{
    QVariantMap payloadMap = m_map.value("error").toMap();
    return payloadMap.value("message").toString();
}


