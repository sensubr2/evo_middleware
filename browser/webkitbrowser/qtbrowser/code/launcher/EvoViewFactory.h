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
*  Task/Module Name    :  View Factory
*  File Name           :  EvoViewFactory.h
*  Author              :  prashanth
*
*  Description         : QT Browser Factory to create Webview
*
******************************************************************************/

#ifndef __EVOVIEWFACTORY_H__
#define __EVOVIEWFACTORY_H__

#include "qndsnetworkcookiejar.h"
#include "webview.h"
#include "EvoGraphicsWebView.h"
#include "browserconfig.h"

class EvoMainWindow;

class EvoAppInfo
{
public:
    EvoAppInfo(EvoWebViewBase* viewBase, const QUrl& launchUrl);
    ~EvoAppInfo();

    EvoWebViewBase* webViewBase() { return m_viewBase; }
    const QUrl& url() {return m_url; }

private:
    EvoWebViewBase* m_viewBase;
    const QUrl& m_url;
};

class EvoViewFactory : public QObject
{
    Q_OBJECT

public:
    EvoViewFactory();
    ~EvoViewFactory();

    EvoAppInfo* createView(EvoMainWindow* parentWidget, const QUrl& url, unsigned int appHandle);

private:
    Q_SLOT void pageUrlChanged(const QUrl& url);
    Q_SLOT void deInitGraphicsView();

    void initGraphicsView(QWidget* parentWidget);

    EvoGraphicsView* m_gView;
    QString m_viewUrl;
};

#endif
