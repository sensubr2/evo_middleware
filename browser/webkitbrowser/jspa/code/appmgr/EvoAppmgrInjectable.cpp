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
*  File Name           :  EvoAppmgrInjectable.cpp
*  Author              :  prashanth
*
*  Description         :  JSPA interface for Multi Application Framework
******************************************************************************/
#include <QString>
#include <QtCore/QMetaType>
#include "wkdebug.h"
#include "EvoAppmgrInjectable.h"

#define WK_DBG(x) WK_JSPA_APPMGR_DBG(x)

EvoAppmgrInjectable::EvoAppmgrInjectable(const EvoAppmgrInjectable& appMgrInjectable)
    : EvoInjectable(appMgrInjectable)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoAppmgrInjectable::EvoAppmgrInjectable()
    : EvoInjectable(QStringList() << QLatin1String("/NDS_EXT/appmgr.js"))
{

    WK_ENTRY_DBG();

    m_jsObjList.append(QPair<QString, QObject*>(QLatin1String("__cisco_AppManager__"), this));

    WK_DBG(("EvoAppmgrInjectable object created"));

    WK_EXIT_DBG();
}

EvoAppmgrInjectable::~EvoAppmgrInjectable()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

void EvoAppmgrInjectable::install(const QVariantMap& options)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

void EvoAppmgrInjectable::uninstall(const QVariantMap& options)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

void EvoAppmgrInjectable::list(const QVariantMap& options)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

void EvoAppmgrInjectable::launch(const QVariantMap& options)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

void EvoAppmgrInjectable::destroy(const QVariantMap& options)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

#include "moc_EvoAppmgrInjectable.cpp"
