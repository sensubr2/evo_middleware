/*****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  View Manager
*  File Name           :  EvoViewManager.h
*  Author              :  prashanth
*
*  Description         : QT Browser WebView Manager
*
******************************************************************************/

#ifndef __EVOVIEWMANAGER_H__
#define __EVOVIEWMANAGER_H__

#include "EvoViewFactory.h"
#include "iconplayer.h"
#include "keyboard/keyboard.h"

class EvoMainWindow : public QWidget
{
public:
    EvoMainWindow();
    ~EvoMainWindow();
};

class EvoViewManager 
{
public:
    EvoViewManager();
    ~EvoViewManager();
    
    // Application Management methods
    void startApp(const unsigned int appHandle, const QUrl& url);
    void stopApp(const unsigned int appHandle);
    void hideApp(const unsigned int appHandle);
    void showApp(const unsigned int appHandle);
    void stopAllApp();
    
    // Utility methods
    unsigned int getCurrentApp() { return m_currentApp; }
    bool evaluateJs(unsigned int appHandle, QString& jsContent);
    QNDSNetworkCookieJar* getCookieJar();
    IconPlayer* getProgressIcon();
    Keyboard* keyboard() { return m_keyBoard;}

private:
    void setCurrentApp(unsigned int appHandle);
    void createKeyBoard();
    void hideKeyBoard();

    EvoViewFactory* m_viewFactory;
    EvoMainWindow* m_mainWindow;
    QMap<unsigned int , EvoAppInfo*> m_appList;
    unsigned int m_currentApp;
    QNDSNetworkCookieJar* m_cookieJar;
    IconPlayer* m_iconPlayer;
    Keyboard* m_keyBoard;
};

#endif /* __EVOVIEWMANAGER_H__ */
