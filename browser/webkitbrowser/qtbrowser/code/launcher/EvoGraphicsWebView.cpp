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
 *  File Name           :  EvoGraphicsWebView.cpp
 *  Author              :  prashanth
 *
 *  Description         : QT Browser Graphisc Web View to display web content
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
#include "EvoGraphicsWebView.h"
#include "wkdebug.h"
#include "browserconfig.h"
#include "browserapplication.h"
#include "EvoLoadingIcon.h"
#include "EvoUtils.h"

#define WK_DBG(x) WK_LAUNCHER_DBG(x)

EvoGraphicsView::EvoGraphicsView(QWidget* gviewParent)
    : QGraphicsView(gviewParent)
{
    WK_ENTRY_DBG();

    setScene(new QGraphicsScene(this));

#ifndef QT_NO_OPENGL
    setViewport(new QGLWidget(gviewParent));
#else
    WK_DBG(("OpenGL not enabled"));
#endif

    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    WK_EXIT_DBG();
}

EvoGraphicsWebView* EvoGraphicsView::createGraphicsWebView(unsigned int appHandle, 
                                        const QStringList& clusterNames)
{
    WK_ENTRY_DBG();

    EvoGraphicsWebView* gWebView = new EvoGraphicsWebView(appHandle, 0, this, clusterNames);
    scene()->addItem(gWebView);
    scene()->setFocusItem(gWebView);

    WK_EXIT_DBG();
    
    return gWebView;
}

EvoGraphicsWebView::EvoGraphicsWebView(unsigned int appHandle, QGraphicsItem* gitemParent, 
                                    QWidget* widget, const QStringList& clusterNames)
    : QGraphicsWebView(gitemParent)
    , m_viewWidget(widget)
    , m_loadingIcon(0)
{
    WK_ENTRY_DBG();

    m_page = new WebPage(WebPage::PageType_Content, appHandle, this, clusterNames);
    this->setPage(m_page);
    m_viewWidget->show();

    WK_EXIT_DBG();
}

EvoGraphicsWebView::~EvoGraphicsWebView()
{
    WK_ENTRY_DBG();
    
    if (m_loadingIcon) {
        delete m_loadingIcon;
        m_loadingIcon = 0;
    }

    WK_EXIT_DBG();
}

bool EvoGraphicsWebView::launchKeyboard(QWebFrame* frame)
{
    bool isLaunched = false;
    
    WK_ENTRY_DBG();
    
#ifndef ENABLE_QT5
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
#endif

    WK_EXIT_DBG();
    return isLaunched;
}

// FIXME: don't use kind of polling method to launch virtual keyboard. Try to use IME related signals from Qt
void EvoGraphicsWebView::keyPressEvent(QKeyEvent* keyEvent)
{
    WK_ENTRY_DBG();

    // FIXME: Send keyEvent to WebKit first, first priority is to application and use the key only if it didn't consumed it.
    // Currently it is not working for us.

    /* If enter pressed on input text field, launch virtual keyboard */
    if ((Qt::Key_Return == keyEvent->key() || Qt::Key_Enter == keyEvent->key()) && launchKeyboard(this->page()->currentFrame())) {
        keyEvent->accept();
    } else {
        QGraphicsWebView::keyPressEvent(keyEvent);
    }
    
    WK_EXIT_DBG();
}

void EvoGraphicsWebView::startApp(const QUrl& launchUrl)
{
    WK_ENTRY_DBG();

    QGraphicsWebView::load(launchUrl);
    if (m_loadingIcon)   
        m_loadingIcon->showLoadingIcon();
    
    WK_EXIT_DBG();
}

void EvoGraphicsWebView::showApp()
{
    WK_ENTRY_DBG();

    QGraphicsWebView::show();

    if (QGraphicsWebView::isVisible()) {
        QGraphicsWebView::setFocus();
        QApplication::setActiveWindow(m_viewWidget);
        if (m_loadingIcon)   
            m_loadingIcon->showLoadingIcon();
    }  

    WK_EXIT_DBG();
}

void EvoGraphicsWebView::hideApp()
{
    WK_ENTRY_DBG();

    QGraphicsWebView::hide();
    if (m_loadingIcon)
        m_loadingIcon->hideLoadingIcon();

    WK_EXIT_DBG();
}

void EvoGraphicsWebView::stopApp()
{
    WK_ENTRY_DBG();
    
    QGraphicsWebView::stop();
    
    WK_EXIT_DBG();
}

QWebPage* EvoGraphicsWebView::page()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return QGraphicsWebView::page();
}

QWebSettings* EvoGraphicsWebView::settings()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return QGraphicsWebView::settings();
}

void EvoGraphicsWebView::createProgressBar()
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

bool EvoGraphicsWebView::hasFocus()
{
    return QGraphicsWebView::hasFocus();
}

QRect EvoGraphicsWebView::geometry()
{
    return QGraphicsWebView::geometry().toRect();
}

QUrl EvoGraphicsWebView::url()
{
    return QGraphicsWebView::url();
}

void EvoGraphicsWebView::setFocus()
{
    QGraphicsWebView::setFocus();
    m_viewWidget->setFocus();
}

#include "moc_EvoGraphicsWebView.cpp"
