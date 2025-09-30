/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoJspa.cpp
*  Author              :  Saravanan KR
*
*  Description         :  Injects the JSPA related scripts & objects to webframe
*
******************************************************************************/
#include <QObject>
#include <QMetaType>

#include "wkcommon.h"
#include "wkmemory.h"
#include "wkdebug.h"

#include "EvoJspa.h"
#include "amp/EvoAMPInjectable.h"
#include "system/EvoSystemInjectable.h"
#include "appmgr/EvoAppmgrInjectable.h"
#include "filesystem/EvoFileSystemInjectable.h"

#define WK_DBG(x) WK_JSPA_DBG(x)

void EvoJspa::init() {

    // Register meta types
    int metaType = 0;

    metaType = qRegisterMetaType<EvoAMPInjectable>(JSPA_CLUSTER_AMP);
    WK_DBG(("MetaTypes registered for [%s] as type [%d]", JSPA_CLUSTER_AMP, metaType));

    metaType = qRegisterMetaType<EvoSystemInjectable>(JSPA_CLUSTER_SYSTEM);
    WK_DBG(("MetaTypes registered for [%s] as type [%d]", JSPA_CLUSTER_SYSTEM, metaType));

    metaType = qRegisterMetaType<EvoAppmgrInjectable>(JSPA_CLUSTER_APPMGR);
    WK_DBG(("MetaTypes registered for [%s] as type [%d]", JSPA_CLUSTER_APPMGR, metaType));

    metaType = qRegisterMetaType<EvoFileSystemInjectable>(JSPA_CLUSTER_FILESYSTEM);
    WK_DBG(("MetaTypes registered for [%s] as type [%d]", JSPA_CLUSTER_FILESYSTEM, metaType));
}

