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
*  Task/Module Name    :  JSPA
*  File Name                  :  EvoCardData.cpp
*  Author                      :  Sharanagouda R
*
*  Description               :  gets the Smart Card related Information like card Id, check digit and Subscriber Id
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

typedef USHORT (*scInjectGetMethods)(QVariantMap& jsonObj, USHORT propertyID);

typedef struct _WK_SYSTEM_CARD_INFO_METHODS
{
    const char* propertyName;
    scInjectGetMethods getter;
} WK_SYSTEM_CARD_INFO_METHODS;

static USHORT getCardId(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getcardCheckDigit(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getsubscriberId(QVariantMap& jsonObj, USHORT propertyID);

// SC Info related properties
static WK_SYSTEM_CARD_INFO_METHODS f_scMethods[] =
{
    {"cardID", getCardId},
    {"cardCheckDigit", getcardCheckDigit},
    {"subscriberID" , getsubscriberId}
};

int getCardData(QVariantMap& jsonObj, const QVariantList& options)
{
    EvoStringListWrapper optionsList = options;
    USHORT result = ErrorType::ERROR_NONE;
    USHORT scPropSize = 0,
           loopCounter = 0;

    WK_ENTRY_DBG();

    scPropSize = sizeof(f_scMethods)/sizeof(WK_SYSTEM_CARD_INFO_METHODS);

    /* parsing the System methods for valid property */
    for (loopCounter = 0; loopCounter < scPropSize; ++loopCounter) {
        if ((result == ErrorType::ERROR_NONE)
            && optionsList.contains(f_scMethods[loopCounter].propertyName)) {
            WK_DBG(("getCardData : valid property name [%s]", f_scMethods[loopCounter].propertyName));
            if (f_scMethods[loopCounter].getter) {
                result = f_scMethods[loopCounter].getter(jsonObj, loopCounter);
            } else {
                WK_ERROR_DBG(("getCardData: getter is NULL"));
            }
        } else if (result != ErrorType::ERROR_NONE) {
            WK_ERROR_DBG(("getCardData failed: [%d]", result));
            break;
        }
    }

    WK_DBG(("getCardData status : [%d]", result));
    WK_EXIT_DBG();

    return result;
}

static USHORT getCardId(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    DIAGNOSTICS_CA diagnostics = {0};
    UBYTE  cardID[CA_STB_MAX_DATA_LENGTH] = {0};
    USHORT result = ErrorType::ERROR_NONE;

    status = ENGAPIDiagnosticsGetCADiagnostics(&diagnostics);
    if (status == OK) {
        sprintf((char*)cardID, "%011u", (unsigned int)diagnostics.cardID);
        WK_DBG(("Smart card Id [%s]", cardID));
        jsonObj.insert(QLatin1String(f_scMethods[propertyID].propertyName),
                       QVariant(QLatin1String(reinterpret_cast<const char*>(cardID))));
    } else {
        WK_ERROR_DBG(("getCardId: Failed status [%d] ", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getcardCheckDigit(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    DIAGNOSTICS_CA diagnostics = {0};
    UBYTE cardCheckDigit[2];
    USHORT result = ErrorType::ERROR_NONE;

    status = ENGAPIDiagnosticsGetCADiagnostics(&diagnostics);
    if (status == OK) {
        sprintf((char*)cardCheckDigit, "%d", (unsigned int)diagnostics.cardIDCheckdigit);
        WK_DBG(("Smart card checkdigitId [%c]", cardCheckDigit));
        jsonObj.insert(QLatin1String(f_scMethods[propertyID].propertyName),
                       QVariant(QLatin1String(reinterpret_cast<const char*>(cardCheckDigit))));
    } else {
        WK_ERROR_DBG(("getcardCheckDigit: Failed status [%d] ", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getsubscriberId(QVariantMap& jsonObj, USHORT propertyID)
{
    UBYTE  subscriberID[CA_STB_MAX_DATA_LENGTH] = {0};
    USHORT result = ErrorType::ERROR_NONE;

    sprintf((char*)subscriberID, "%011u", (unsigned int)ENGAPIVideoguardGetSubscriberId());
    jsonObj.insert(QLatin1String(f_scMethods[propertyID].propertyName),
                   QVariant(QLatin1String(reinterpret_cast<const char*>(subscriberID))));
    return result;
}

