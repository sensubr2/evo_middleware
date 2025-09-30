/** JSON parsing of response received from CMAF used to test package version,
 *  package install and uninstall
 */

#include "cmafinstallresponse.h"
#include "cmafevent.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>

CmafInstallResponse::CmafInstallResponse(CmafEvent event)
{
    UpdateCmafInstallResponse(event);
}

void CmafInstallResponse::UpdateCmafInstallResponse(CmafEvent event)
{
    QJsonDocument jsonResponse = QJsonDocument::fromJson(event.response().toUtf8());
    QJsonObject jsonObject = jsonResponse.object();

    m_map = jsonObject.toVariantMap();
}

QString CmafInstallResponse::clientContext()
{
    return m_map.value("clientContext").toString();
}

QString CmafInstallResponse::errorMessage()
{
    QVariantMap error = m_map.value("error").toMap();
    return error.value("message").toString();
}

QString CmafInstallResponse::status()
{
    return m_map.value("status").toString();
}
