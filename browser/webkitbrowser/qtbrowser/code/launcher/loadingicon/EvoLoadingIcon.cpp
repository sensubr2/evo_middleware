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
*  Task/Module Name    :  QT Browser Progressbar
*  File Name           :  EvoLoadingIcon.cpp
*  Author              :  Jose Lejin PJ
*
*  Description         :  Qt Browser Progressbar implementation.
*
******************************************************************************/
extern "C" {
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
}

#ifdef interrupt
#undef interrupt
#endif

#include "wkdebug.h"
#include "browserconfig.h"
#include "browserapplication.h"
#include "EvoLoadingIcon.h"
#include "wkglue.h"

#define WK_DBG(x) WK_LAUNCHER_DBG(x)

EvoLoadingIcon::EvoLoadingIcon(EvoWebViewBase* parentView)
    : m_isPageLoaded(false)
    , m_useNativeLoadingIcon(false)
    , m_view(parentView)
{
    WK_ENTRY_DBG();

    m_useNativeLoadingIcon = BrowserConfig::shared().isNativeLoadingIcon();
    if (!m_useNativeLoadingIcon) {
        m_internalLoadingIcon = IconPlayer::getInstance();
    } else {
        WKGLUE_SetPageLoadingStatus(false);
    }
    WK_EXIT_DBG();
}

EvoLoadingIcon::~EvoLoadingIcon()
{
    WK_ENTRY_DBG();

    finishLoading(true);

    WK_EXIT_DBG();
}

void EvoLoadingIcon::startLoading()
{
    WK_ENTRY_DBG();

// TO Remove : Once Qt5 Loading icon issue is resolved
#ifndef ENABLE_QT5
    if (m_view->hasFocus()) {
        start();
    } else {
        stop();
    }
    m_isPageLoaded = false;
#endif

    WK_EXIT_DBG();
}

void EvoLoadingIcon::finishLoading(bool value)
{
    WK_ENTRY_DBG();

// TO Remove : Once Qt5 Loading icon issue is resolved
#ifndef ENABLE_QT5
    stop();
    m_isPageLoaded = true;
#endif
    WK_EXIT_DBG();
}

void EvoLoadingIcon::start()
{
    WK_ENTRY_DBG();

    if(m_useNativeLoadingIcon) {
        WKGLUE_SetPageLoadingStatus(true);
        APPMGRShowLoadingIcon();
     } else {
        // TODO: need to Relook once MultiApp has been realised
        m_internalLoadingIcon->start(m_view->geometry());
    }

    WK_EXIT_DBG();
}

void EvoLoadingIcon::stop()
{
    WK_ENTRY_DBG();

    if(m_useNativeLoadingIcon) {
        APPMGRHideLoadingIcon();
        WKGLUE_SetPageLoadingStatus(false); 
    } else {
        m_internalLoadingIcon->stop();
    }

    WK_EXIT_DBG();
}

void EvoLoadingIcon::showLoadingIcon()
{
    WK_ENTRY_DBG();

    //check if webpage is loaded already? if it is, no need to show loading icon
    if (!m_isPageLoaded) {
        startLoading();
    }

    WK_EXIT_DBG();
}

void EvoLoadingIcon::hideLoadingIcon()
{
    WK_ENTRY_DBG();
    stop();
    WK_EXIT_DBG();
}

#include "moc_EvoLoadingIcon.cpp"

