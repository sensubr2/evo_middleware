/**
 * The Class CmafInstallResponse is used to parse the json response it gets from CMAF,
 * for testing the installing of package.
 */

#ifndef CMAFINSTALLRESPONSE_H
#define CMAFINSTALLRESPONSE_H

#include "cmafevent.h"

class CmafInstallResponse
{
public:
    CmafInstallResponse(CmafEvent event);
    void UpdateCmafInstallResponse(CmafEvent event);
    QString errorMessage();
    QString status();
    QString clientContext();

private:
    QVariantMap m_map;
};

#endif // CMAFINSTALLRESPONSE_H
