/**
 * The Class CmafInstallResponse is used to parse the json response it gets from CMAF,
 * for testing the installing of package.
 */

#ifndef CMAFPACKAGEVERSIONRESPONSE_H
#define CMAFPACKAGEVERSIONRESPONSE_H

#include "cmafevent.h"

class CmafPackageVersionResponse
{
public:
    CmafPackageVersionResponse(CmafEvent event);
    QString result();
    QString getErrorMessage();

private:
    QVariantMap m_map;
};

#endif // CMAFINSTALLRESPONSE_H
