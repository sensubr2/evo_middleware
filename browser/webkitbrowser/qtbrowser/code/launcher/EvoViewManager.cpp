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
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webview Manager(App life cycle manager)
*  File Name           :  EvoViewManager.cpp
*  Author              :  prashanth
*
*  Description         :
*
******************************************************************************/

#include "wkdebug.h"
#include "EvoViewManager.h"
#include "browserconfig.h"
#include "browserapplication.h"
#include "EvoCluster.h"

#define WK_DBG(x) WK_LAUNCHER_DBG(x)

static const int f_invalidAppId = 0;

EvoMainWindow::EvoMainWindow()
    : QWidget(0, Qt::FramelessWindowHint)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoMainWindow::~EvoMainWindow()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoViewManager::EvoViewManager()
    : m_viewFactory(new EvoViewFactory())
    , m_mainWindow(0)
    , m_cookieJar(0)
    , m_iconPlayer(0)
    , m_keyBoard(0)
{
    WK_ENTRY_DBG();
    m_appList.clear();
    WK_EXIT_DBG();
}

EvoViewManager::~EvoViewManager()
{
    WK_ENTRY_DBG();

    if (m_viewFactory) {
        delete m_viewFactory;
        m_viewFactory = 0;
    }

    if (!m_appList.empty()) {
        qDeleteAll(m_appList);
        m_appList.clear();
    }

    WK_EXIT_DBG();
}

void EvoViewManager::startApp(unsigned int appHandle, const QUrl& url)
{
    WK_ENTRY_DBG();

    WK_DBG(("startApp called for appHandle : [%d]", appHandle));

    if (!m_mainWindow) {
        m_mainWindow = new EvoMainWindow();
        m_mainWindow->setGeometry(BrowserConfig::shared().getGeometry());
    }

    EvoAppInfo* appData = m_viewFactory->createView(m_mainWindow, url, appHandle);

    if (appData) {
        appData->webViewBase()->startApp(url);
        m_appList.insert(appHandle, appData);
        m_mainWindow->show();

        if (!m_keyBoard) {
            // creates singleton instance, which will be deleted when mainwindow
            // gets deleted
            createKeyBoard();
        }
        showApp(appHandle);
    } else {
        WK_ERROR_DBG(("Failed to create View for appHandle : [%d]!!!", appHandle));
    }

    WK_EXIT_DBG();
}

void EvoViewManager::stopApp(unsigned int appHandle)
{
    WK_ENTRY_DBG();

    WK_DBG(("stopApp called for appHandle : [%d]", appHandle));

    if (m_appList.contains(appHandle)) {
        EvoAppInfo* appData = m_appList[appHandle];
        m_appList.remove(appHandle);
        appData->webViewBase()->stopApp();
        delete appData;

        if (m_appList.count() == 0) {
            m_mainWindow->close();
            delete m_mainWindow;
            m_mainWindow = 0;
            m_cookieJar = 0;
            m_iconPlayer = 0;
            m_keyBoard = 0;
            m_appList.clear();
        }
    } else {
        WK_ERROR_DBG(("appHandle : [%d] not Found !!!", appHandle));
    }

    WK_EXIT_DBG();
}

void EvoViewManager::showApp(unsigned int appHandle)
{
    WK_ENTRY_DBG();

    WK_DBG(("showApp called for appHandle : [%d]", appHandle));

    if (m_appList.contains(appHandle)) {
        hideKeyBoard();
        EvoAppInfo* appData = m_appList[appHandle];
        appData->webViewBase()->showApp();
        setCurrentApp(appHandle);
    } else {
        WK_ERROR_DBG(("appHandle : [%d] not Found !!!", appHandle));
    }

    WK_EXIT_DBG();
}

void EvoViewManager::hideApp(unsigned int appHandle)
{
    WK_ENTRY_DBG();

    WK_DBG(("hideApp called for appHandle : [%d]", appHandle));

    if (m_appList.contains(appHandle)) {
        EvoAppInfo* appData = m_appList[appHandle];
        appData->webViewBase()->hideApp();
    } else {
        WK_ERROR_DBG(("appHandle : [%d] not Found !!!", appHandle));
    }

    WK_EXIT_DBG();
}

void EvoViewManager::hideKeyBoard()
{
    WK_ENTRY_DBG();

    if (m_keyBoard) {
        if (m_keyBoard->isVisible()) {
            m_keyBoard->hideKeyBoard();
        }
    }

    WK_EXIT_DBG();
}

void EvoViewManager::createKeyBoard()
{
    WK_ENTRY_DBG();

    // Create Script And Object Injection List
    QStringList clustersName;

#ifdef FEATURE_CHINESE_INPUT_METHOD
    clustersName << QLatin1String(CLUSTER_NAME_IME);
#endif
    m_keyBoard = new Keyboard(m_mainWindow, new WebPage(WebPage::PageType_Keyboard,
                        f_invalidAppId, m_mainWindow, clustersName));
    m_keyBoard->load(BrowserConfig::shared().getVirtualKeyboardUrl());
    m_keyBoard->setGeometry(BrowserConfig::shared().getVirtualKeyboardGeometry());

    WK_EXIT_DBG();
}

void EvoViewManager::setCurrentApp(unsigned int appHandle)
{
    WK_ENTRY_DBG();

    m_currentApp = appHandle;

    WK_EXIT_DBG();
}

bool EvoViewManager::evaluateJs(unsigned int appHandle, QString& response)
{
    bool retVal = false;

    WK_ENTRY_DBG();

    if (m_appList.contains(appHandle)) {
        EvoAppInfo* appData = m_appList[appHandle];
        EvoWebViewBase* view = appData->webViewBase();

        retVal = QMetaObject::invokeMethod(view->page()->mainFrame(), "evaluateJavaScript",
                        Qt::AutoConnection, Q_ARG(QString, response));
    } else {
        WK_ERROR_DBG(("appHandle : [%d] not Found !!!", appHandle));
    }

    WK_EXIT_DBG();
    return retVal;
}

QNDSNetworkCookieJar* EvoViewManager::getCookieJar()
{
    WK_ENTRY_DBG();

    if (!m_cookieJar) {
        // m_cookieJar will be deleted when m_mainWindow is deleted
        m_cookieJar = new QNDSNetworkCookieJar(m_mainWindow);
    }

    WK_EXIT_DBG();
    return m_cookieJar;
}

IconPlayer* EvoViewManager::getProgressIcon()
{
    WK_ENTRY_DBG();

    if (!m_iconPlayer) {
        // m_iconPlayer will be deleted when m_mainWindow is deleted
        m_iconPlayer = new IconPlayer(m_mainWindow);
    }

    WK_EXIT_DBG();
    return m_iconPlayer;
}

