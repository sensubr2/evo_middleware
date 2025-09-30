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
*  File Name           :  EvoLoadingIcon.h
*  Author              :  Jose Lejin PJ
*
*  Description         :  Qt Browser Progressbar implementation.
*
******************************************************************************/
#ifndef _EVOLOADINGICON_H_
#define _EVOLOADINGICON_H_

#include "iconplayer.h"
#include "webview.h"
#include "EvoGraphicsWebView.h"

class EvoLoadingIcon : public QObject
{
    Q_OBJECT
public:
    EvoLoadingIcon(EvoWebViewBase *parentView);
    ~EvoLoadingIcon();

    void start();
    void stop();
    void hideLoadingIcon();
    void showLoadingIcon();

public slots:
    void startLoading();
    void finishLoading(bool);

private:
    IconPlayer *m_internalLoadingIcon;
    bool m_isPageLoaded;
    bool m_useNativeLoadingIcon;
    EvoWebViewBase* m_view;
};

#endif /* _EVOLOADINGICON_H_ */

