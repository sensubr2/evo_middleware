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
 *  Task/Module Name    :  QT Web View
 *  File Name           :  webview.cpp
 *  Author              :
 *
 *  Description         : QT Browser Web View
 *
 ******************************************************************************/

#include <QApplication>
#ifdef ENABLE_QT5
#include <QtWidgets>
#include <QtWebKitWidgets>
#else
#include <QtGui>
#include <QtWebKit>
#endif /* ENABLE_QT5 */
#include <QtNetwork>
#include "webview.h"
#include "wkdebug.h"
#include "browserconfig.h"
#include "browserapplication.h"
#include "EvoLoadingIcon.h"
#include "EvoUtils.h"

#define WK_DBG(x) WK_LAUNCHER_DBG(x)

WebView::WebView(unsigned int appHandle, QWidget* webViewParent, const QStringList& clusterNames)
    : QWebView(webViewParent)
    , m_loadingIcon(0)
{
    WK_ENTRY_DBG();

    m_page = new WebPage(WebPage::PageType_Content, appHandle, this, clusterNames);
    this->setPage(m_page);
    m_page->setView(this);

    WK_EXIT_DBG();
}

WebView::~WebView()
{
    WK_ENTRY_DBG();

    if (m_loadingIcon) {
        delete m_loadingIcon;
        m_loadingIcon = 0;
    }

    WK_EXIT_DBG();
}

bool WebView::launchKeyboard(QWebFrame* frame)
{
    bool isLaunched = false;

    WK_ENTRY_DBG();
    // :focus pseudo selector will return the focused element.
    // Below CSS selector can be used to do the whole operation of isEditableElement(), but
    // for readability it is not used.

    // "input:not([type="button"]):not([type="checkbox"]):not([type="color"]):not([type="file"])
    // :not([type="image"]):not([type="radio"]):not([type="range"]):not([readonly]):not([disabled])
    // :focus,textarea:not([readonly]):not([disabled]):focus"
    QWebElement element = frame->findFirstElement(QLatin1String(":focus"));

    if (EvoUtils::isEditableElement(element)) {
        Keyboard* keyboard = BrowserApplication::getInstance()->viewManager()->keyboard();
        keyboard->show(element, this);
        isLaunched = true;
        WK_DBG(("keyboard is launched"));
    }

    WK_EXIT_DBG();
    return isLaunched;
}

// FIXME: don't use kind of polling method to launch virtual keyboard. Try to use IME related signals from Qt
void WebView::keyPressEvent(QKeyEvent* keyEvent)
{
    WK_ENTRY_DBG();

    // FIXME: Send event to WebKit first, first priority is to application and use the key only if it didn't consumed it.
    // Currently it is not working for us.

    /* If enter pressed on input text field, launch virtual keyboard */
    if ((Qt::Key_Return == keyEvent->key() || Qt::Key_Enter == keyEvent->key()) && launchKeyboard(this->page()->currentFrame())) {
        keyEvent->accept();
    } else {
        QWebView::keyPressEvent(keyEvent);
    }

    WK_EXIT_DBG();
}

void WebView::startApp(const QUrl& launchUrl)
{
    WK_ENTRY_DBG();

    QWebView::load(launchUrl);
   // Show loading icon on starting the load itself
    if (m_loadingIcon)
        m_loadingIcon->showLoadingIcon();

    WK_EXIT_DBG();
}

void WebView::showApp()
{
    WK_ENTRY_DBG();

    QWebView::show();

    if (QWebView::isVisible()) {
        QWebView::setFocus();
        QApplication::setActiveWindow(this);
        if (m_loadingIcon)
            m_loadingIcon->showLoadingIcon();
    }

    WK_EXIT_DBG();
}

void WebView::stopApp()
{
    WK_ENTRY_DBG();

    QWebView::stop();

    WK_EXIT_DBG();
}

void WebView::hideApp()
{
    WK_ENTRY_DBG();

    QWebView::hide();
    if (m_loadingIcon)
        m_loadingIcon->hideLoadingIcon();

    WK_EXIT_DBG();
}

QWebPage* WebView::page()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return QWebView::page();
}

QWebSettings* WebView::settings()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return QWebView::settings();
}

void WebView::createProgressBar()
{
    WK_ENTRY_DBG();

    m_loadingIcon = new EvoLoadingIcon(this);

    if (m_loadingIcon) {
        connect(this->page(), SIGNAL(loadStarted()), m_loadingIcon, SLOT(startLoading()));
        connect(this->page(), SIGNAL(loadFinished(bool)), m_loadingIcon, SLOT(finishLoading(bool)));
    } else {
        WK_ERROR_DBG(("Failed to create EvoLoadingIcon instance"));
    }

    WK_EXIT_DBG();
}

bool WebView::hasFocus()
{
    return QWebView::hasFocus();
}

QRect WebView::geometry()
{
    return QWebView::geometry();
}

QUrl WebView::url()
{
    return QWebView::url();
}

void WebView::setFocus()
{
    return QWebView::setFocus();
}

#include "moc_webview.cpp"
