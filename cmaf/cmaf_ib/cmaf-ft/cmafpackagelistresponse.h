/**
 * The Class CmafPackageListResponse is used to parse the json response it gets from CMAF,
 * for testing the packagelist and verifying if the package that is installed is exist or not.
 */

#ifndef CMAFPACKAGELISTR0ESPONSE
#define CMAFPACKAGELISTRESPONSE
#include "cmafevent.h"
class CmafPackageListResponse
{
public:
    CmafPackageListResponse(CmafEvent event);
    QString count();
    QStringList packagelist();
private:
    QVariantMap m_map;
};
#endif // CMAFPACKAGELISTRESPONSE
