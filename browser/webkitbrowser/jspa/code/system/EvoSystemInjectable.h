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
*  File Name           :  EvoSystemInjectable.h
*  Author              :  prashanth
*
*  Description         :  Injects the JSPA related scripts & objects to webframe
*
******************************************************************************/
#ifndef __EVOSYSTEMINJECTABLE_H__
#define __EVOSYSTEMINJECTABLE_H__

#include <QVariant>
#include "EvoInjectable.h"

namespace ErrorType {
    enum {
        ERROR_NONE = 0,
        ERROR_INFORMATION_UNAVAILABLE = 1,
        ERROR_INVALID_VALUE = 2,
        ERROR_READ_ONLY = 3,
        ERROR_TIMEOUT = 4
    };
}

typedef int (*systemInjectGetMethods)(QVariantMap& jsonObj, const QVariantList& options);
typedef int (*systemInjectSetMethods)(const QVariantMap& jsonObj);

typedef struct _WK_SYSTEM_JSPA_METHODS
{
    const char* property_name;
    systemInjectGetMethods getter;
    systemInjectSetMethods setter;

} WK_SYSTEM_JSPA_METHODS;

class EvoSystemInjectable : public EvoInjectable
{
    Q_OBJECT

public:
    Q_INVOKABLE EvoSystemInjectable();
    Q_INVOKABLE EvoSystemInjectable(const EvoSystemInjectable& sysInjectable);
    virtual ~EvoSystemInjectable();

    Q_INVOKABLE QVariantMap getSystemInfo(const QString& propertyId, const QVariantList& options);
    Q_INVOKABLE QVariantMap setSystemInfo(const QString& propertyId, const QVariantMap& systemInfo);
};

int getVideoControl(QVariantMap& jsonObj, const QVariantList& options);
int setVideoControl(const QVariantMap& jsonObj);

#ifdef FEATURE_HDSUPPORT
int getHdmiStatus(QVariantMap& jsonObj, const QVariantList& options);
int setHdmiStatus(const QVariantMap& jsonObj);
#endif /* FEATURE_HDSUPPORT */

int getStbData(QVariantMap& jsonObj, const QVariantList& options);
int getActiveSystemContextData(QVariantMap& jsonObj, const QVariantList& options);
int getCardData(QVariantMap& jsonObj, const QVariantList& options);
int getUpnpData(QVariantMap& jsonObj, const QVariantList& options);
int getIPData(QVariantMap& jsonObj, const QVariantList& options);
#endif
