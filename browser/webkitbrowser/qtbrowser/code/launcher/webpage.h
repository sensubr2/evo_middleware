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
 *  Task/Module Name    :  QT Web Page
 *  File Name           :  webpage.h
 *  Author              :
 *
 *  Description         : QT Browser Web Page
 *
 ******************************************************************************/

#ifndef _WEBPAGE_H
#define _WEBPAGE_H

#ifdef ENABLE_QT5
#include <QtWidgets>
#else
#include <QtGui>
#endif /* ENABLE_QT5 */
#include <QtNetwork>
#include <QStringList>
#include <QWebPage>
#include "qndsresourcemanager.h"


QT_BEGIN_NAMESPACE
class QWebPage;
QT_END_NAMESPACE

class EvoCluster;

class WebPage : public QWebPage
{
    Q_OBJECT

public:
    enum PageType{PageType_Content, PageType_Keyboard, PageType_Max};
    enum ErrorDomain{Network_Error = 1, SSL_Error};

    WebPage(PageType pageType, unsigned int appId, QObject *webPageParent = 0, const QStringList& clusterNames = QStringList());
    ~WebPage();

    virtual bool extension(Extension extension, const ExtensionOption *option = 0, ExtensionReturn *output = 0);
    virtual bool supportsExtension(Extension extension) const;
    unsigned int appHandle() const { return m_appHandle;}

    Q_SLOT bool shouldInterruptJavaScript();

protected:
    void javaScriptAlert(QWebFrame *originatingFrame, const QString &msg);
    bool javaScriptConfirm(QWebFrame *originatingFrame, const QString &msg);
    bool javaScriptPrompt(QWebFrame *originatingFrame, const QString &msg, const QString &defaultValue, QString *result);
    void javaScriptConsoleMessage(const QString &message, int lineNumber, const QString &sourceID);

    QString userAgentForUrl(const QUrl& url) const;

#if !defined(QT_NO_OPENSSL) && defined(FEATURE_SSL)
    Q_SLOT void sslErrors(QNetworkReply *reply, const QList<QSslError> &sslError);
#endif    
    Q_SLOT void closeWindow();
    Q_SLOT void drawAtOnceTimeout();
    Q_SLOT void allowScreenUpdate(bool);
    Q_SLOT void disallowScreenUpdate();

private:
    void applySettings();
    void initDrawAtOnce();

    QNDSResourceManager *m_networkManager;
    EvoCluster *m_cluster;
    PageType m_pageType;
    bool m_inProgress;
    bool m_isDrawAtOnce;
    int m_drawAtOnceTimeout;
    QTimer m_drawAtOnceTimer;
    QUrl m_sslUrl;
    int m_sslErrorCode;      
    unsigned int m_appHandle;
};

#endif // _WEBPAGE_H
