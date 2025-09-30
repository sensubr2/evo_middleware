/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  QT Browser
*  Task/Module Name         :  JSPA
*  File Name                :  EvoIPStatus.cpp
*  Author                   :  Murali M
*
*  Description              :  gets the IP related information.
*
******************************************************************************/
extern "C" {
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apidlddg.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apidld.h"
#include "locator.h"
#include "api_dvci.h"
#include "apierror.h"
#include "apioig.h"


/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "stream.h"
#include "appip.h"
#include "ip.h"
#include "transportstream.h"
#include "diagnostics.h"
#include "parental.h"
#include "videoguard.h"
#include "storage.h"
#include "system.h"
#include "wkdebug.h"
#include "wkmemory.h"
}

#include <QString>
#include <QLatin1String>
#include "EvoSystemInjectable.h"
#include "EvoStringListWrapper.h"


#define WK_DBG(x)  WK_JSPA_SYS_DBG(x)

typedef USHORT (*ipStatusInjectGetMethods)(QVariantMap& jsonObj, USHORT propertyID);

typedef struct _WK_SYSTEM_IP_STATUS_METHODS
{
    const char* propertyName;
    ipStatusInjectGetMethods getter;
} WK_SYSTEM_IP_STATUS_METHODS;

namespace IpConnectionStatus {
    enum {
        IP_INFO_UNKNOWN = 1,
        IP_INFO_ACQUIRING,
        IP_INFO_SUCCESS,
        IP_INFO_FAILED,
        IP_INFO_ERROR
    };
}

static USHORT getIPStatus(QVariantMap& jsonObj, USHORT propertyID);

// IP Status methods info
static WK_SYSTEM_IP_STATUS_METHODS f_IPStatusMethods[] =
{
    {"ipStatus", getIPStatus},
};

int getIPData(QVariantMap& jsonObj, const QVariantList& options)
{
    EvoStringListWrapper optionsList = options;
    USHORT result = ErrorType::ERROR_NONE;
    USHORT ipStatusPropSize = 0,
           loopCounter = 0;

    WK_ENTRY_DBG();

    ipStatusPropSize = sizeof(f_IPStatusMethods)/sizeof(WK_SYSTEM_IP_STATUS_METHODS);

    /* parsing the System methods for valid property */
    for (loopCounter = 0; loopCounter < ipStatusPropSize; ++loopCounter) {
        if ((result == ErrorType::ERROR_NONE)
            && optionsList.contains(f_IPStatusMethods[loopCounter].propertyName)) {
            WK_DBG(("getIPData : valid property name [%s]", f_IPStatusMethods[loopCounter].propertyName));
            if (f_IPStatusMethods[loopCounter].getter) {
                result = f_IPStatusMethods[loopCounter].getter(jsonObj, loopCounter);
            } else {
                WK_ERROR_DBG(("getIPData: getter is NULL"));
            }
        } else if (result != ErrorType::ERROR_NONE) {
            WK_ERROR_DBG(("getIPData failed: [%d]", result));
            break;
        }
    }

    WK_DBG(("getIPData status : [%d]", result));
    WK_EXIT_DBG();

    return result;
}

static USHORT getIPStatus(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    DIAGNOSTIC_PARAMETER ipStatusInfo = {{0}};
    USHORT ipConnectionStatus = 0;

    WK_ENTRY_DBG();

    status = ENGAPIIPGetIPDiagnostics(STB_IP_CONNECTION_STATUS, &ipStatusInfo, INVALID_DEV);

    WK_DBG(("ENGAPIIPGetIPDiagnostics status : [%d]", status));

    if (status == OK) {
        switch(ipStatusInfo.ip_status) {
            case IP_STATUS_UNKNOWN:
                ipConnectionStatus = IpConnectionStatus::IP_INFO_UNKNOWN;
                break;
            case IP_STATUS_ACQUIRING:
                ipConnectionStatus= IpConnectionStatus::IP_INFO_ACQUIRING;
                break;
            case IP_STATUS_SUCCESS:
                ipConnectionStatus = IpConnectionStatus::IP_INFO_SUCCESS;
                break;
            case IP_STATUS_FAILED:
                ipConnectionStatus = IpConnectionStatus::IP_INFO_FAILED;
                break;
            default:
                break;
        }
    } else {
        WK_ERROR_DBG(("getIPStatus: ENGAPIIPGetIPDiagnostics status:[%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    if (result == ErrorType::ERROR_NONE)
        jsonObj.insert(QLatin1String("ipStatus"), QVariant(ipConnectionStatus));


    WK_DBG(("ip_status = [%d],[%d] ", status, ipStatusInfo.ip_status));

    WK_EXIT_DBG();

    return result;

}

