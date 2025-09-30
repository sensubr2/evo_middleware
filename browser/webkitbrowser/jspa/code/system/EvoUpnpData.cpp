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
*  File Name                :  EvoUpnpData.cpp
*  Author                   :  Murali Mohan
*
*  Description              :  gets the UPNP related Information like friendly name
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


/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "stream.h"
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


#define WK_DBG(x) WK_JSPA_SYS_DBG(x)

typedef USHORT (*upnpInjectGetMethods)(QVariantMap& jsonObj, USHORT propertyID);

typedef struct _WK_SYSTEM_UPNP_INFO_METHODS
{
    const char* propertyName;
    upnpInjectGetMethods getter;
} WK_SYSTEM_UPNP_INFO_METHODS;

static USHORT getFriendlyName(QVariantMap& jsonObj, USHORT propertyID);

// SC Info related properties
static WK_SYSTEM_UPNP_INFO_METHODS f_upnpMethods[] =
{
    {"friendlyName", getFriendlyName},
};

int getUpnpData(QVariantMap& jsonObj, const QVariantList& options)
{
    EvoStringListWrapper optionsList = options;
    USHORT result = ErrorType::ERROR_NONE;
    USHORT upnpPropSize = 0,
           loopCounter = 0;

    WK_ENTRY_DBG();

    upnpPropSize = sizeof(f_upnpMethods)/sizeof(WK_SYSTEM_UPNP_INFO_METHODS);

    /* parsing the System methods for valid property */
    for (loopCounter = 0; loopCounter < upnpPropSize; ++loopCounter) {
        if ((result == ErrorType::ERROR_NONE)
            && optionsList.contains(f_upnpMethods[loopCounter].propertyName)) {
            WK_DBG(("getUpnpData : valid property name [%s]", f_upnpMethods[loopCounter].propertyName));
            if (f_upnpMethods[loopCounter].getter) {
                result = f_upnpMethods[loopCounter].getter(jsonObj, loopCounter);
            } else {
                WK_ERROR_DBG(("getUpnpData: getter is NULL"));
            }
        } else if (result != ErrorType::ERROR_NONE) {
            WK_ERROR_DBG(("getUpnpData failed: [%d]", result));
            break;
        }
    }

    WK_DBG(("getUpnpData status : [%d]", result));
    WK_EXIT_DBG();

    return result;
}

static USHORT getFriendlyName(QVariantMap& jsonObj, USHORT propertyID)
{
    USHORT result = ErrorType::ERROR_NONE;
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
    STATUS status = ERROR;
    STORAGE_UPNP_DEVICE_SETTINGS storageDeviceSetting = {0};
    UBYTE  friendlyname[EPGE_NV_MAX_FRIENDLY_NAME_SIZE] = {0};

    status = ENGAPIStorageGetUpnpDeviceSettings(&storageDeviceSetting);
    if (status == OK) {
        sprintf((char*)friendlyname, "%s", storageDeviceSetting.friendly_name);
        WK_DBG(("UPNP Friendly Name is [%s]", friendlyname));
        jsonObj.insert(QLatin1String(f_upnpMethods[propertyID].propertyName),
                       QVariant(QLatin1String(reinterpret_cast<const char*>(friendlyname))));
    } else {
        WK_ERROR_DBG(("getFriendlyName: Failed status [%d] ", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
#else
    WK_ERROR_DBG(("getFriendlyName: Feature not enabled"));
    result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;

    return result;
#endif
}

