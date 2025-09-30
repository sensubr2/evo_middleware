/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  Graphics WebView class
*  File Name           :  EvoGraphicsWebView.h
*  Author              :  prashanth
*
*  Description         :  QT Browser Graphisc Web View
*
******************************************************************************/

#ifndef _EVOGRAPHICSWEBVIEW_H_
#define _EVOGRAPHICSWEBVIEW_H_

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
 
class EvoLoadingIcon;

class EvoGraphicsWebView : public QGraphicsWebView, public EvoWebViewBase
{
    Q_OBJECT

public:
    EvoGraphicsWebView(unsigned int appHandle = 0, QGraphicsItem* gitemParent = 0, 
                QWidget* widget = 0, const QStringList& clusterNames = QStringList());
    ~EvoGraphicsWebView();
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
    QWidget* m_viewWidget;
protected:
    void keyPressEvent(QKeyEvent* keyEvent);

private:
    WebPage *m_page;
    EvoLoadingIcon* m_loadingIcon;
};

class EvoGraphicsView : public QGraphicsView
{
    Q_OBJECT

Q_SIGNALS:
    void videoLayerSetVisible_signal(bool);

public:
    EvoGraphicsView(QWidget* gviewParent = 0);
    ~EvoGraphicsView() {}

    EvoGraphicsWebView* createGraphicsWebView(unsigned int appHandle = 0, const QStringList& clusterNames = QStringList());
};

#endif  /* _EVOGRAPHICSWEBVIEW_H_ */
