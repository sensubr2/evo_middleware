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
*  Task/Module Name    :  Webview Factory implementation
*  File Name           :  EvoViewFactory.cpp
*  Author              :  prashanth
*
*  Description         :  Factory class to create the webview/GraphhicsWebviews
*
******************************************************************************/
#include <QObject>
#include <QtCore>
#ifdef ENABLE_QT5
#include <QtWidgets>
#include <QtWebKitWidgets>
#else
#include <QtGui>
#include <QtWebKit>
#endif /* ENABLE_QT5 */
#include <QtNetwork>
#include <QKeyEvent>
#include <QWebView>
#include <QtNetwork/QSslCertificate>
#include <QtNetwork/QSslSocket>
#include <QWebSettings>

#include "wkcfg.h"
#include "wkcommon.h"
#include "wkmemory.h"
#include "wkdebug.h"

#include "EvoViewFactory.h"
#include "browserapplication.h"
#include "EvoCluster.h"
#include "EvoUtils.h"

#define WK_DBG(x) WK_LAUNCHER_DBG(x)

static void initializeClusters(QStringList& clusters);
static void applyViewSetting(EvoWebViewBase* webViewBase, QWidget* widget);
static void setConfigurations(EvoWebViewBase* webViewBase, QWidget* widget);
static void initCookie(EvoWebViewBase* webViewBase);
static void setTransparentBackground(EvoWebViewBase* webViewBase, QWidget* widget);
static void readDefaultCSSFileContent(QByteArray &cssFileContent);

EvoAppInfo::EvoAppInfo(EvoWebViewBase* viewBase, const QUrl& launchUrl)
    : m_viewBase(viewBase)
    , m_url(launchUrl)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoAppInfo::~EvoAppInfo()
{
    if (m_viewBase) {
        delete m_viewBase;
        m_viewBase = 0;
    }
}

EvoViewFactory::EvoViewFactory()
    : m_gView(0)
    , m_viewUrl(QLatin1String(""))
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoViewFactory::~EvoViewFactory()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoAppInfo* EvoViewFactory::createView(EvoMainWindow* parentWidget, const QUrl& url, unsigned int appHandle)
{
    QStringList clustersName;
    QRect appBoundArea = BrowserConfig::shared().getGeometry();
    EvoAppInfo* appInfo = 0;
    QWidget* widget = 0;
    EvoWebViewBase* webViewBase = 0;

    WK_ENTRY_DBG();

    initializeClusters(clustersName);

    m_viewUrl = url.toString(QUrl::RemoveFragment);

    if (BrowserConfig::shared().isGraphicsViewEnabled()) {
        WK_DBG(("using QGraphicsWebView"));
        initGraphicsView(parentWidget);
        EvoGraphicsWebView* gWebView = m_gView->createGraphicsWebView(appHandle, clustersName);
        gWebView->setGeometry(QRectF(appBoundArea));
        webViewBase = gWebView;
        widget = m_gView;
        appInfo = new EvoAppInfo(gWebView, url);
        QObject::connect(m_gView, SIGNAL(destroyed()), this, SLOT(deInitGraphicsView()));
        QObject::connect(gWebView, SIGNAL(urlChanged(const QUrl&)),
                         this, SLOT(pageUrlChanged(const QUrl&)));
    } else {
        WK_DBG(("using QWebView"));
        WebView* view = new WebView(appHandle, parentWidget, clustersName);
        webViewBase = view ;
        widget = view;
        appInfo = new EvoAppInfo(view, url);
        QObject::connect(view, SIGNAL(urlChanged(const QUrl&)),
                         this, SLOT(pageUrlChanged(const QUrl&)));
    }

    widget->setFixedSize(appBoundArea.width(), appBoundArea.height());
    widget->setWindowFlags(Qt::FramelessWindowHint);
    widget->setFocusPolicy(Qt::StrongFocus);
    widget->setContextMenuPolicy(Qt::PreventContextMenu);

    applyViewSetting(webViewBase, widget);

    if (BrowserConfig::shared().isProgressIconEnabled())
        webViewBase->createProgressBar();

    WK_EXIT_DBG();
    return appInfo;
}

void EvoViewFactory::initGraphicsView(QWidget* parentWidget)
{
    if (!m_gView) {
        m_gView = new EvoGraphicsView(parentWidget);
    }
}

void EvoViewFactory::deInitGraphicsView()
{
    m_gView = 0;
}

void EvoViewFactory::pageUrlChanged(const QUrl& url)
{
    WK_DBG(("urlChanged"));

#ifdef ENABLE_DMSCD_TEMP_FIX
    QNDSNetworkCookieJar* cookieJar = BrowserApplication::getInstance()->viewManager()->getCookieJar();
    cookieJar->deleteDMSessionCookies();
#endif

    if (m_viewUrl != url.toString(QUrl::RemoveFragment)) {
        /* URL Changed is fired in case of page and history navigation.
           Page refresh and reload time also its fired.
           video tag source change time player will destory and create
           automatically from qpa plugin. Its not fired video tag src change time.
        */
        // TODO: History navigation does not start playback if video tag is present - to be investigated

        // NOTE: javaScriptWindowObjectCleared signal is not emitted while moving back in history
        // as the frame is restored from the page save cache.

        // Problem: Media Player destroy will not happen during the page transition
        wkTearDownActiveMediaPlayer();
    }

    m_viewUrl = url.toString(QUrl::RemoveFragment);
}

static void initializeClusters(QStringList& clusters)
{
    WK_ENTRY_DBG();

#ifdef FEATURE_CHINESE_INPUT_METHOD
    clusters << QLatin1String(CLUSTER_NAME_IME);
#endif
#ifdef FEATURE_WEBKIT_LEGACY_PLUGINS
    clusters << QLatin1String(CLUSTER_NAME_PLUGIN);
#endif
    clusters << QLatin1String(CLUSTER_NAME_FORM_CONTROL);
    if (BrowserConfig::shared().isMemoryProfileEnabled()) {
        clusters << QLatin1String(CLUSTER_NAME_MEMORY_PROFILE);
    }
#ifdef FEATURE_JSPA
    clusters << QLatin1String(JSPA_CLUSTER_AMP);
    clusters << QLatin1String(JSPA_CLUSTER_SYSTEM);
    clusters << QLatin1String(JSPA_CLUSTER_APPMGR);
    clusters << QLatin1String(JSPA_CLUSTER_FILESYSTEM);
#endif

/* Custom injectable for project specific javascript injection. */
#ifdef WEBKIT_BROWSER_CUSTOM_INJECTIONS
    clusters << QLatin1String(CLUSTER_NAME_CUSTOM_INJECTION);
#endif /* WEBKIT_BROWSER_CUSTOM_INJECTIONS */

    WK_EXIT_DBG();
}

static void applyViewSetting(EvoWebViewBase* webViewBase, QWidget* widget)
{
    WK_ENTRY_DBG();

    setConfigurations(webViewBase, widget);
    initCookie(webViewBase);

    WK_EXIT_DBG();
}

static void setConfigurations(EvoWebViewBase* webViewBase, QWidget* widget)
{
    QByteArray cssFileContent;

    WK_ENTRY_DBG();
    readDefaultCSSFileContent(cssFileContent);

    if (BrowserConfig::shared().isBackgroundTransparent()) {
        setTransparentBackground(webViewBase, widget);
    }

#ifndef ENABLE_QT5
#ifdef FEATURE_WEBKIT_LEGACY_PLUGINS
    webViewBase->settings()->setAttribute(QWebSettings::PluginsEnabled , true);
#endif
    webViewBase->settings()->setCSSMediaType(QLatin1String(WEBKIT_BROWSER_CSS_MEDIA_TYPE));
#endif /* !ENABLE_QT5 */

    webViewBase->settings()->setMaximumPagesInCache(BrowserConfig::shared().getMaximumPagesToCache());

    if (!cssFileContent.isEmpty()) {
        webViewBase->settings()->setUserStyleSheetUrl(QUrl(QLatin1String(("data:text/css;charset=utf-8;base64,")
                                                + cssFileContent.toBase64())));
    }

    if (!BrowserConfig::shared().isScrollbarEnabled()) {
        webViewBase->page()->mainFrame()->setScrollBarPolicy(Qt::Horizontal, Qt::ScrollBarAlwaysOff);
        webViewBase->page()->mainFrame()->setScrollBarPolicy(Qt::Vertical, Qt::ScrollBarAlwaysOff);
    }

    if (BrowserConfig::shared().getRemoteInspectorPort()) {
        // Set Dynamic Property
        webViewBase->page()->setProperty("_q_webInspectorServerPort", BrowserConfig::shared().getRemoteInspectorPort());
    }

#if !defined(QT_NO_OPENSSL) && defined(FEATURE_SSL)
        QList<QSslCertificate> dCaCertificates = QSslSocket::defaultCaCertificates();
        // Check if ssl certificates are already added to the database
        if (dCaCertificates.count()== 0)
        {
            // Get the certificates from path and add as default certificates
            const QList<QSslCertificate> certificates = QSslCertificate::fromPath(BrowserConfig::shared().getSSLCertificatesPath(), QSsl::Pem, QRegExp::Wildcard);
            QSslSocket::addDefaultCaCertificates (certificates);
        }

        WK_DBG(("CaCertificates Count --> %d", QSslSocket::defaultCaCertificates().count()));
#endif
        WK_EXIT_DBG();
}

static void setTransparentBackground(EvoWebViewBase* webViewBase, QWidget* widget)
{
    WK_ENTRY_DBG();

    if (BrowserConfig::shared().isGraphicsViewEnabled()) {
        // Change the white color to transparent background
        widget->setStyleSheet(QLatin1String("QGraphicsView { background-color: transparent }"));
        widget->parentWidget()->setStyleSheet(QLatin1String("QWidget { background-color: transparent }"));
        QWebPage *page = webViewBase->page();
        QPalette palette = page->palette();
#if ENABLE_QT5
        // workaround (small alpha instead of null alpha) - to be removed once Qt fixed
        palette.setBrush(QPalette::Base, QColor::fromRgbF(0, 0, 0, 0.005));
#else
        palette.setBrush(QPalette::Base, QColor::fromRgbF(0, 0, 0, 0.0));
#endif
        page->setPalette(palette);

    } else {
        // Change the white color to transparent background
        widget->setStyleSheet(QLatin1String("QWebView { background : transparent }"));
        widget->parentWidget()->setStyleSheet(QLatin1String("QWidget { background : transparent }"));
        // Note: Setting translucent for the view attributes, does not show the
        // progress bar update in the media playback
    }

    WK_EXIT_DBG();
}

static void initCookie(EvoWebViewBase* webViewBase)
{
    WK_ENTRY_DBG();

    QNDSNetworkCookieJar* cookieJar = BrowserApplication::getInstance()->viewManager()->getCookieJar();
    QObject* cookieJarParent = cookieJar->parent();
    webViewBase->page()->networkAccessManager()->setCookieJar(cookieJar);
    cookieJar->setParent(cookieJarParent);
    cookieJar->setDiskStorageEnabled(true);

    WK_EXIT_DBG();
}

static void readDefaultCSSFileContent(QByteArray &cssFileContent)
{
    QFile cssFile;

    WK_ENTRY_DBG();

    if (cssFileContent.isEmpty()) {
        QUrl fileUrl(BrowserConfig::shared().getDefaultStyleSheetUrl());
        WK_DBG(("Reading content of file %s", fileUrl.toString().toLatin1().data()));

        if (BrowserConfig::shared().isFileAllowedForDirectAccess(fileUrl)) {
            cssFile.setFileName(BrowserConfig::shared().getDefaultStyleSheetUrl());
            if (cssFile.open(QIODevice::ReadOnly)) {
                cssFileContent = cssFile.readAll();
                cssFile.close();
            } else {
                WK_ERROR_DBG(("Unable to open default css file"));
            }
        } else {
            int cssFileContentSize;
            WK_DBG(("Direct access not allowed, accessing via MW"));
            cssFileContent = BrowserConfig::shared().getDefaultStyleSheetUrl().toUtf8();
            const char* cssFileUrl = cssFileContent.constData();
            if (EvoUtils::getFileSize(cssFileUrl, cssFileContentSize)) {
                cssFileContent.resize(cssFileContentSize);
                if (cssFileContent.size() >= cssFileContentSize) {
                    // Get css file content in cssFileContent
                    if (!EvoUtils::readFile(cssFileUrl, cssFileContent.data(), cssFileContentSize)) {
                        WK_ERROR_DBG(("Unable to read CSS  file(%s)", cssFileUrl));
                    }
                } else {
                    WK_ERROR_DBG(("Allocated read buffer size[%d] is less than file content size[%d]",
                        cssFileContent.size(), cssFileContentSize));
                }
            } else {
                WK_ERROR_DBG(("Unable to get file size(%s)", cssFileUrl));
            }
        }
    }

    WK_EXIT_DBG();

}

#include "moc_EvoViewFactory.cpp"
