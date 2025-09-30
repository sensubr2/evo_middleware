/**
 * The Class CmafPackageInfoResponse is used to parse the json response it gets from CMAF,
 * for testing the information contained in the package.
 */

#ifndef CMAFPACKAGEINFORESPONSE
#define CMAFPACKAGEINFORESPONSE
#include "cmafevent.h"

class CmafPackageInfoResponse
{
public:
    CmafPackageInfoResponse(CmafEvent event);
    QString errorMessage();
    QString status();
    QString packageId();
    QString PackageVersion();
    QString PackageName();
    bool isAppInFocus(const QString &userInterfaceId) const;

private:
    QVariantMap m_map;
};

#endif // CMAFPACKAGEINFORESPONSE
