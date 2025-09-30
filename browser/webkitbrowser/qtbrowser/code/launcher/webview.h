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
*  Task/Module Name    :  WebView class
*  File Name           :  webview.h
*  Author              :  prashanth
*
*  Description         :  QT Browser Web View provides a widget that is used 
*                         to view and edit web documents
*
******************************************************************************/
#ifndef _WEBVIEW_H
#define _WEBVIEW_H

#ifdef ENABLE_QT5
#include <QtWidgets>
#include <QtWebKitWidgets>
#else
#include <QtGui>
#include <QtWebKit>
#endif /* ENABLE_QT5 */
#include <QtNetwork>
#include "EvoWebViewBase.h"
#include "webpage.h"
#include "keyboard/keyboard.h"
 
QT_BEGIN_NAMESPACE
class QWebView;
QT_END_NAMESPACE

class EvoLoadingIcon;

class WebView : public QWebView, public EvoWebViewBase
{
    Q_OBJECT

Q_SIGNALS:
    void videoLayerSetVisible_signal(bool);

public:
    WebView(unsigned int appHandle = 0, QWidget *webViewParent = 0, 
            const QStringList& clusterNames = QStringList());
    ~WebView();
    bool launchKeyboard(QWebFrame *frame);
    
    void startApp(const QUrl& launchUrl);
    void showApp();
    void stopApp();
    void hideApp();
    void createProgressBar();
    bool hasFocus();
    QRect geometry();
    QUrl url();
    void setFocus();

    QWebPage* page();
    QWebSettings* settings();

protected:
    void keyPressEvent(QKeyEvent *keyEvent);

private:
    WebPage *m_page;
    EvoLoadingIcon *m_loadingIcon;
};

#endif // _WEBVIEW_H
