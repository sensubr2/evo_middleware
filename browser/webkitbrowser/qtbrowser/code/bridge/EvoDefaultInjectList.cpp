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
*  Task/Module Name    :  QT Browser Script Injection
*  File Name           :  EvoDefaultInjectList.cpp
*  Author              :  Saravanan KR
*
*  Description         :  Provides infrastructure for other modules to inject
*                         javascript code and objects to webframe
*
******************************************************************************/

#include <QString>

#include "wkcommon.h"
#include "wkdebug.h"
#include "browserconfig.h"

#include "EvoCluster.h"
#include "EvoIme.h"
#include "EvoMemoryProfile.h"

#include "EvoDefaultInjectList.h"

#define WK_DBG(x) WK_INJECTABLE_DBG(x)

void EvoDefaultInjectList::init() {
    int metaType = 0;

#ifdef FEATURE_CHINESE_INPUT_METHOD
    metaType = qRegisterMetaType<EvoIme>(CLUSTER_NAME_IME);
    WK_DBG(("MetaTypes registered for [%s] as type [%d]", CLUSTER_NAME_IME, metaType));
#endif
#ifdef FEATURE_WEBKIT_LEGACY_PLUGINS
    metaType = qRegisterMetaType<EvoPluginInjectable>(CLUSTER_NAME_PLUGIN);
    WK_DBG(("MetaTypes registered for [%s] as type [%d]", CLUSTER_NAME_PLUGIN, metaType));
#endif
    metaType = qRegisterMetaType<EvoFormInjectable>(CLUSTER_NAME_FORM_CONTROL);
    WK_DBG(("MetaTypes registered for [%s] as type [%d]", CLUSTER_NAME_FORM_CONTROL, metaType));
    if(BrowserConfig::shared().isMemoryProfileEnabled()) {
        metaType = qRegisterMetaType<EvoMemoryProfile>(CLUSTER_NAME_MEMORY_PROFILE);
        WK_DBG(("MetaTypes registered for [%s] as type [%d]", CLUSTER_NAME_MEMORY_PROFILE, metaType));
    }
}

EvoFormInjectable::EvoFormInjectable(const EvoFormInjectable& other)
    : EvoInjectable(other)
{
}

EvoFormInjectable::EvoFormInjectable()
    : EvoInjectable(QStringList() << QLatin1String("/NDS_EXT/FormControls.js"))
{
}

EvoPluginInjectable::EvoPluginInjectable(const EvoPluginInjectable& other)
    : EvoInjectable(other)
{
}

EvoPluginInjectable::EvoPluginInjectable()
    : EvoInjectable(QStringList() << QLatin1String("/NDS_EXT/LegacyPlugins.js"))
{
}

#include "moc_EvoDefaultInjectList.cpp"

