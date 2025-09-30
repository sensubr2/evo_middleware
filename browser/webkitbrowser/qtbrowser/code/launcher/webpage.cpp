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
 *  File Name           :  webpage.cpp
 *  Author              :
 *
 *  Description         : QT Browser Web Page
 *
 ******************************************************************************/
#ifdef ENABLE_QT5
#include <QtWidgets>
#include <QtWebKitWidgets>
#else
#include <QtGui>
#include <QtWebKit>
#endif /* ENABLE_QT5 */
#include <QtNetwork>
#include <QSslError>
#include "cmcwebkitqt.h"

#include "wkcommon.h"
#include "webpage.h"
#include "browserapplication.h"
#include "EvoFile.h"
#include "wkmemory.h"
#include "wkdebug.h"

#include "EvoUtils.h"
#include "EvoCluster.h"

#define WK_DBG(x) WK_LAUNCHER_DBG(x)

static void readErrorPageContent(QByteArray &errorPageContent);

WebPage::WebPage(PageType pageType, unsigned int appId, QObject *webPageParent, const QStringList& clusterNames)
    : QWebPage(webPageParent)
    , m_cluster(new EvoCluster(mainFrame(), clusterNames))
    , m_pageType(pageType)
    , m_inProgress(false)
    , m_isDrawAtOnce(false)
    , m_drawAtOnceTimeout(0)
    , m_drawAtOnceTimer(this)
#if !defined(QT_NO_OPENSSL) && defined(FEATURE_SSL)
    , m_sslErrorCode(QSslError::NoError)
#endif
    , m_appHandle(appId)
{
    WK_ENTRY_DBG();

    // TODO: Do we need to keep NetworkAccessManager per QWebPage or can we keep only instance?
    // Create the networkaccess manager and set it to QWebPage
    m_networkManager = new QNDSResourceManager();
    setNetworkAccessManager(m_networkManager);

    applySettings();
   if (PageType_Content == m_pageType) {
#if !defined(QT_NO_OPENSSL) && defined(FEATURE_SSL)
        connect(this->networkAccessManager(), SIGNAL(sslErrors(QNetworkReply *, const QList<QSslError> &)),this, SLOT(sslErrors(QNetworkReply *, const QList<QSslError> &)));
#endif
        connect(this, SIGNAL(windowCloseRequested()), this, SLOT(closeWindow()));
    }

    m_isDrawAtOnce = BrowserConfig::shared().isDrawAtOnce();

    if (m_isDrawAtOnce)
        initDrawAtOnce();

    WK_EXIT_DBG();
}

WebPage::~WebPage()
{
    // loading an empty will unload the exisitng page and sends onunload event to
    // all frames.
    mainFrame()->load(QUrl());
    if (m_networkManager) {
        delete m_networkManager;
    }
    m_appHandle = 0;
}

void WebPage::applySettings()
{
    // TODO: Move page instance specific settings here.
    m_networkManager->setProxy(BrowserConfig::shared().getHttpProxy());

    if (PageType_Content == m_pageType) {
        /* Allow parent/child window to exit/close browser instance */
        settings()->setAttribute(QWebSettings::JavascriptCanCloseWindows, true);
    }
}

void WebPage::initDrawAtOnce()
{
    WK_ENTRY_DBG();

    m_drawAtOnceTimeout = (BrowserConfig::shared().getDrawAtOnceTimeout() * 1000);

    if (m_drawAtOnceTimeout > 0) {
        QObject::connect(&m_drawAtOnceTimer, SIGNAL(timeout()), this, SLOT(drawAtOnceTimeout()));
    }

    connect(this, SIGNAL(loadStarted()), this, SLOT(disallowScreenUpdate()));
    connect(this, SIGNAL(loadFinished(bool)), this, SLOT(allowScreenUpdate(bool)));

    WK_EXIT_DBG();
}

void WebPage::javaScriptAlert(QWebFrame *originatingFrame, const QString& msg)
{
    WK_JS_DBG(("Java Alert : %s ", msg.toLatin1().data()));
    WK_IEX_DBG(("[IEX]-Webkit - Java Alert : %s ", msg.toLatin1().data()));
}

bool WebPage::javaScriptConfirm(QWebFrame *originatingFrame, const QString& msg)
{
    WK_JS_DBG(("Java Alert Confirm : %s ", msg.toLatin1().data()));
    return true;
}

bool WebPage::javaScriptPrompt(QWebFrame *originatingFrame, const QString& msg, const QString& defaultValue, QString* result)
{
    WK_JS_DBG(("Java Alert Prompt : %s ", msg.toLatin1().data()));
    return true;
}

void WebPage::javaScriptConsoleMessage(const QString& message, int lineNumber, const QString& sourceID)
{
    WK_JS_DBG(("Java Alert Console : %s, line no : [%d], source : %s",
        message.toLatin1().data(), lineNumber, sourceID.toLatin1().data()));
}

void WebPage::closeWindow()
{
    WK_DBG(("windowCloseRequested from page, exiting current application"));
    WKENGINIT_Exit(WK_EXIT_STATE_CURRENT);
}

QString WebPage::userAgentForUrl(const QUrl& url) const
{
    static QString firstPart;

    /* Based on URL(argument of this function), we can change the UserAgent String.
     * But now we are sending same useragent string for all URL.
     */
    if (firstPart.isNull()) {
        QString firstPartTemp;
        firstPartTemp.reserve(300);
        firstPartTemp += QString::fromLatin1("Mozilla/5.0 (");
        firstPartTemp += BrowserConfig::shared().getDeviceName();
        firstPartTemp += QString::fromLatin1("; ");
#if defined(QT_NO_OPENSSL)
        /* No SSL support */
        firstPartTemp += QString::fromLatin1("N; ");
#endif
        /* Operating system */
#if defined(Q_OS_LINUX)
        firstPartTemp += QString::fromLatin1("Linux");
#else
        #error "QtWebKit is not supported in non posix platforms"
#endif
        firstPartTemp += QString::fromLatin1(")");

        /* Browser engine type */
        firstPartTemp += QString::fromLatin1(" AppleWebKit (KHTML, like Gecko) ");

        firstPartTemp.squeeze();
        firstPart = firstPartTemp;
    }

    /* Application name and other info */
    QString appName = QCoreApplication::applicationName();

    appName.append(QString::fromLatin1(" CiscoBrowser/") +
                   QString::fromLatin1(getWebkitBrowserVersion()));

    if (QString::fromLatin1(qVersion()).startsWith(QString::fromLatin1("5."))) {
        appName.append(QString::fromLatin1(" Qt5WebKit"));
    } else {
        appName.append(QString::fromLatin1(" Qt48WebKit"));
    }

    appName.append(QString::fromLatin1("/") +
                   QString::number(CMC_WEBKITQT_WEBKIT_MAJOR) +
                   QString::fromLatin1(".") +
                   QString::number(CMC_WEBKITQT_WEBKIT_MINOR) +
                   QString::fromLatin1(".") +
                   QString::number(CMC_WEBKITQT_WEBKIT_PATCH));

    return firstPart + appName;
}

#if !defined(QT_NO_OPENSSL) && defined(FEATURE_SSL)
void WebPage::sslErrors(QNetworkReply *reply, const QList<QSslError> &sslError)
{
    /* Get the first error from the list */
    m_sslErrorCode = sslError.at(0).error();
    m_sslUrl = reply->url();
}
#endif

bool WebPage::supportsExtension(Extension extensionType) const
{
    bool isSupported = false;
    /* we are not supporting extension(QWebPage::ChooseMultipleFilesExtension) for multiple file selection
       as clicking on file upload button creates a new window which is resricted currently. Only ErrorPageExtension is supported
    */
    WK_DBG(("ExtensionType - value[%d]", extensionType));
    if (PageType_Content == m_pageType && QWebPage::ErrorPageExtension == extensionType) {

        isSupported = true;
    }

    return isSupported;
}

bool WebPage::extension (Extension extensionType, const ExtensionOption *option, ExtensionReturn *output)

{
    const QWebPage::ErrorPageExtensionOption* info = static_cast<const QWebPage::ErrorPageExtensionOption*>(option);
    QWebPage::ErrorPageExtensionReturn* errorPage = static_cast<QWebPage::ErrorPageExtensionReturn*>(output);
    QByteArray errorPageContent;
    ErrorDomain errorDomain;
    int errorCode;

    if (m_sslUrl == info->url) {
        errorDomain = SSL_Error;
        errorCode = m_sslErrorCode;
        WK_ERROR_DBG(("SSL Failure - error[%d] Url[%s]", errorCode, qPrintable(m_sslUrl.toString())));
        m_sslUrl.clear();
    } else {
        errorDomain = Network_Error;
        errorCode   = info->error;
        WK_ERROR_DBG(("Network Failure - ErrorCode[%d] Url[%s] Error<%s>", info->error,
            qPrintable(info->url.toString()), qPrintable(info->errorString)));
    }

    // Read Error page content into errorPageContent buffer
    readErrorPageContent(errorPageContent);

    if (!errorPageContent.isEmpty()) {
        errorPage->content = errorPageContent;
        errorPageContent.clear();
    } else {
        errorPage->content = QString(QLatin1String("<body bgcolor='white'>Error Domain: %1, Error Code: %2</body>")).arg(errorDomain).arg(errorCode).toUtf8();
    }

     /*
     * Form the Base URL with required parmater such as error code and error page url
     * eg: "file:///NDS/config/fileError.htm?errorCode=<error_type>.<error_number>&errorURL=<url_on_which_error_occurred>"
     * Here "errorCode" is a combination of ErrorDomain (Network or SSL) and Error number (QSslError::SslError or QNetworkReply::NetworkError)
     */
    QByteArray url = QUrl::toPercentEncoding(info->url.toString(), ":/");  //excludes characters (: & /) from being percent encoded
    QString errorPageURL = QString(QLatin1String("%1?errorCode=%2.%3&lang=%4&errorURL=%5")).arg(BrowserConfig::shared().getErrorPageUrl().toString()).arg(errorDomain).arg(errorCode).arg(BrowserConfig::shared().getCurrentISO639Language()).arg(QLatin1String(url));
    errorPage->baseUrl = QUrl(errorPageURL);

    // Qt won't emit loadFinished on network error. So emit explicitly for loadFinished slot actions.
    emit loadFinished(false);

    return true;
}

static void readErrorPageContent(QByteArray &errorPageContent)
{
    if (errorPageContent.isEmpty()) {
        WK_DBG(("Reading Error page Content"));
        int errorContentSize;

        if (BrowserConfig::shared().isFileAllowedForDirectAccess(BrowserConfig::shared().getErrorPageUrl())) {
            QFile errorPage(BrowserConfig::shared().getErrorPageUrl().path());
            if (errorPage.open(QIODevice::ReadOnly)) {
                errorPageContent = errorPage.readAll();
            } else {
                WK_ERROR_DBG(("Unable to open Error Page file(%s)", qPrintable(errorPage.fileName())));
            }
            errorPage.close();
        } else {
            QByteArray errorPageBytes = BrowserConfig::shared().getErrorPageUrl().toString().toUtf8();
            const char* errorPageUrl = errorPageBytes.constData();
            if (EvoUtils::getFileSize(errorPageUrl, errorContentSize)) {
                errorPageContent.resize(errorContentSize);
                if (errorPageContent.size() >= errorContentSize) {
                    // Get error page content in errorPageContent
                    if (!EvoUtils::readFile(errorPageUrl, errorPageContent.data(), errorContentSize)) {
                        WK_ERROR_DBG(("Unable to read Error page file(%s)", errorPageUrl));
                    }
                } else {
                    WK_ERROR_DBG(("m_errorContentBuffer size is less than actual errorContentSize"));
                }
            } else {
                WK_ERROR_DBG(("Unable to get size of Error Page file(%s)", errorPageUrl));
            }
        }
    }
}

// This will be invoked when a JS execution is taking long time.
// Returning false will continue execution.
// TODO: Discuss internally how to handle this in an hang scenario.
bool WebPage::shouldInterruptJavaScript()
{
    WK_ERROR_DBG(("WebPage::shouldInterruptJavaScript is called and returning false"));
    return false;
}

void WebPage::drawAtOnceTimeout()
{
    WK_ENTRY_DBG();

    WK_DBG(("Draw At Once resource download waiting timedout. Enabling painting."));
    m_drawAtOnceTimer.stop();
    BrowserApplication::getInstance()->allowUpdateRequest();

    WK_EXIT_DBG();
}

void WebPage::disallowScreenUpdate()
{
    WK_ENTRY_DBG();

    if (!m_inProgress) {
        m_inProgress = true;

        WK_DBG(("Draw At Once - Started Loading and Disabling painting."));
        BrowserApplication::getInstance()->disallowUpdateRequest();
        if ((m_drawAtOnceTimeout > 0) && (!m_drawAtOnceTimer.isActive())) {
            m_drawAtOnceTimer.start(m_drawAtOnceTimeout);
        }
    }

    WK_EXIT_DBG();
}

void WebPage::allowScreenUpdate(bool value)
{
    WK_ENTRY_DBG();

    if (m_inProgress) {
        m_inProgress = false;

        WK_DBG(("Draw At Once - Finished Loading and Enabling painting."));
        BrowserApplication::getInstance()->allowUpdateRequest();
        if (m_drawAtOnceTimer.isActive()) {
            m_drawAtOnceTimer.stop();
        }
    }

    WK_EXIT_DBG();
}

#include "moc_webpage.cpp"
