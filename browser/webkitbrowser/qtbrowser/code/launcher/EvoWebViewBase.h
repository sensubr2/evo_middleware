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
*  Task/Module Name    :  WebView base class
*  File Name           :  EvoWebViewBase.h
*  Author              :  prashanth
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOWEBVIEWBASE_H_
#define _EVOWEBVIEWBASE_H_

class EvoWebViewBase
{
public:
    EvoWebViewBase() {}
    virtual ~EvoWebViewBase() {}

    virtual void startApp(const QUrl& url) = 0;
    virtual void stopApp() = 0;
    virtual void hideApp() = 0;
    virtual void showApp() = 0;
    virtual void createProgressBar() = 0;
    virtual bool hasFocus() = 0;
    virtual QRect geometry() = 0;
    virtual QUrl url() = 0;
    virtual void setFocus() = 0;

    virtual QWebPage* page() = 0;
    virtual QWebSettings* settings() = 0;
};

#endif /* _EVOWEBVIEWBASE_H_ */
