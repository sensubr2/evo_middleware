/*****************************************************************************
*  Copyright (c) 2016  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  QT Browser Script Injection
*  File Name           :  EvoCustomInjectList.cpp
*  Author              :  Vimalesh S
*
*  Description         :  Provides infrastructure for project specific JS to inject
*                         javascript code for the application to use by defualt.
*                         The feature is enabled under WEBKIT_BROWSER_CUSTOM_INJECTIONS
*                         feature diversity flag. Refer wkcfg.h for more info
*
******************************************************************************/

#include <QString>

#include "wkcfg.h"

#ifdef WEBKIT_BROWSER_CUSTOM_INJECTIONS
#include "wkcommon.h"
#include "wkdebug.h"
#include "browserconfig.h"

#include "EvoCluster.h"
#include "EvoCustomInjectList.h"

#define WK_DBG(x) WK_INJECTABLE_DBG(x)

void EvoCustomInjectList::init(){
    int metaType = 0;

    metaType = qRegisterMetaType<EvoCustomInjectable>(CLUSTER_NAME_CUSTOM_INJECTION);
    WK_DBG(("MetaTypes registered for [%s] as type [%d]", CLUSTER_NAME_CUSTOM_INJECTION, metaType));
}

EvoCustomInjectable::EvoCustomInjectable(const EvoCustomInjectable& other)
    : EvoInjectable(other)
{
}

EvoCustomInjectable::EvoCustomInjectable()
    : EvoInjectable(QStringList() << WEBKIT_BROWSER_CUSTOM_INJECTIONS )
{

}

#include "moc_EvoCustomInjectList.cpp"

#endif /* WEBKIT_BROWSER_CUSTOM_INJECTIONS */