/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoSystemInjectable.cpp
*  Author              :  prashanth
*
*  Description         :  gets and sets the STB related Information
*
******************************************************************************/
#include "wkdebug.h"
#include "EvoSystemInjectable.h"
#include <QString>
#include <QtCore/QMetaType>

#define WK_DBG(x) WK_JSPA_SYS_DBG(x)

static WK_SYSTEM_JSPA_METHODS f_systemMethods[] =
{
    {(const char*)"STBInfo", getStbData, 0},
    {(const char*)"ActiveSystemContext", getActiveSystemContextData, 0},
    {(const char*)"VideoControl", getVideoControl, setVideoControl},
    {(const char*)"UpnpInfo", getUpnpData, 0},
    {(const char*)"CardInfo", getCardData, 0},
    {(const char*)"IPInfo", getIPData, 0},
#ifdef FEATURE_HDSUPPORT
    {(const char*)"HDMIInfo", getHdmiStatus, setHdmiStatus}
#endif
};

EvoSystemInjectable::EvoSystemInjectable(const EvoSystemInjectable& sysInjectable)
    : EvoInjectable(sysInjectable)
{
}

EvoSystemInjectable::EvoSystemInjectable()
    : EvoInjectable(QStringList() << QLatin1String("/NDS_EXT/system.js"))
{
    WK_ENTRY_DBG();

    m_jsObjList.append(QPair<QString, QObject*>(QLatin1String("__cisco_Device__"), this));

    WK_DBG(("EvoSystemInjectable object created"));

    WK_EXIT_DBG();
}

EvoSystemInjectable::~EvoSystemInjectable()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

QVariantMap EvoSystemInjectable::getSystemInfo(const QString& propertyId, const QVariantList& options)
{
    int result          = ErrorType::ERROR_INVALID_VALUE;
    int systemPropSize  = 0;
    QVariantMap jsonObj;
    QVariantMap map;
    QVariantMap errorObj;

    WK_ENTRY_DBG();

    systemPropSize = sizeof(f_systemMethods)/sizeof(WK_SYSTEM_JSPA_METHODS);

    /* parsing the System methods for valid property */
    for (int index = 0; (index < systemPropSize); index++) {
        if (propertyId == QLatin1String(f_systemMethods[index].property_name)) {
            WK_DBG(("getSystemInfo : valid property property_name:[%s]", f_systemMethods[index].property_name));
            if (f_systemMethods[index].getter) {
                result = f_systemMethods[index].getter(jsonObj, options);
            } else {
                WK_ERROR_DBG(("getSystemInfo: getter is NULL"));
            }
            break;
        }
    }

    /* filling the error object with result */
    errorObj.insert(QLatin1String("code"), result);
    map.insert(QLatin1String("error"), QVariant(errorObj));

    WK_DBG(("getSystemInfo: retVal[%d]", result));

    if (result == ErrorType::ERROR_NONE) {
        map.insert(QLatin1String("data"), QVariant(jsonObj));
    }

    WK_EXIT_DBG();
    return map;
}

QVariantMap EvoSystemInjectable::setSystemInfo(const QString& propertyId, const QVariantMap& jsonObj)
{
    int result = ErrorType::ERROR_INVALID_VALUE;
    int systemPropSize   = 0;
    QVariantMap map;
    QVariantMap errorObj;

    WK_ENTRY_DBG();

    systemPropSize = sizeof(f_systemMethods)/sizeof(WK_SYSTEM_JSPA_METHODS);

    /* parsing the System methods for valid property */
    for (int index = 0; (index < systemPropSize); index++) {
        if (propertyId == QLatin1String(f_systemMethods[index].property_name)) {
            WK_DBG(("setSystemInfo : valid property property_name:[%s]", f_systemMethods[index].property_name));
            if (f_systemMethods[index].setter) {
                result = f_systemMethods[index].setter(jsonObj);
            } else {
                WK_ERROR_DBG(("setSystemInfo: setter is NULL"));
            }
            break;
        }
    }

    WK_DBG(("setSystemInfo:retVal[%d]", result));

    /* filling the error object with result */
    errorObj.insert(QLatin1String("code"), result);

    map.insert(QLatin1String("error"), QVariant(errorObj));

    WK_EXIT_DBG();
    return map;
}

#include "moc_EvoSystemInjectable.cpp"
