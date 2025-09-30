/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  QT Browser
 *  Task/Module Name    :  QT Browser Keyboard
 *  File Name           :  keyboard.cpp
 *  Author              :
 *
 *  Description         : QT Browser Virtual Keyboard
 *
 ******************************************************************************/

#include <QApplication>
#include <QWebPage>
#include <QWebFrame>
#include <QString>

#include "wkdebug.h"
#include "wkcommon.h"
#include "keyboard.h"

#define WK_DBG(x) WK_KEYBOARD_DBG(x)

namespace NDS {

#ifdef WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES
//Helpers
static QVariantMap widgetBounds(QWidget* widget)
{
    QVariantMap bounds;
    if (widget) {
        // Get the bounds of the Wiget
        QRect rect = widget->geometry();
        bounds["x"] = rect.x();
        bounds["y"] = rect.y();
        bounds["width"] = rect.width();
        bounds["height"] = rect.height();
        // really Needed ?
        bounds["left"] = rect.left();
        bounds["top"] = rect.top();
        bounds["right"] = rect.right();
        bounds["bottom"] = rect.bottom();
    }

    return bounds;
}

static void setWidgetBounds(QWidget* widget, const QVariantMap& bounds)
{
    if (widget) {
        QRect newRect = widget->geometry();
        // only take the valid params, if it is invalid just keep the old
        if (bounds["x"].isValid())
            newRect.moveLeft(bounds["x"].toInt()); // don't use setX, it will just move the left to the given pos. it will alter the width
        if (bounds["y"].isValid())
            newRect.moveTop(bounds["y"].toInt()); // don't use setY, it will just move the left to the given pos. it will alter the hright
        if (bounds["width"].isValid())
            newRect.setWidth(bounds["width"].toInt());
        if (bounds["height"].isValid())
            newRect.setHeight(bounds["height"].toInt());
        widget->setGeometry(newRect);
    }
}
#endif //WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES

Keyboard::Keyboard(QWidget* keyBoardParent, QWebPage* webPage)
    : QWebView(keyBoardParent)
    , m_browser(this)
    , m_page(webPage)
    , m_qWebView(0)
{
    WK_ENTRY_DBG();

    // Use the same WebPage class used in WebView. Because it has its own QNetworkManager object
    if (m_page) {
        setPage(m_page);
        m_page->setView(this);
    }

    // Disable scrollbars
    this->page()->mainFrame()->setScrollBarPolicy(Qt::Horizontal, Qt::ScrollBarAlwaysOff);
    this->page()->mainFrame()->setScrollBarPolicy(Qt::Vertical, Qt::ScrollBarAlwaysOff);

    // Keyboard background should be transparent
    QPalette colorPalette = this->page()->palette();
    colorPalette.setBrush(QPalette::Base, Qt::transparent);
    this->page()->setPalette(colorPalette);
    setAttribute(Qt::WA_OpaquePaintEvent, false);

    // setGeometry(0,0,0,0);
    // we can't use window.{moveTo,moveBy,resizeTo,resizeBy}, because it requires window to be associated. Here
    // KeyBoard is a qwidget not qwindow. so it won't work.

    // geometryChangeRequested(QRect) signal will be emitted when window.{moveTo,moveBy,resizeTo,resizeBy} called.
    //connect(this->page(), SIGNAL(geometryChangeRequested(QRect)),
    //        this, SLOT(geometryChangeRequested(QRect)));

    QObject::connect(this->page()->mainFrame(), SIGNAL(javaScriptWindowObjectCleared()), this, SLOT(addToWindowObject()));

    WK_EXIT_DBG();
}

Keyboard::~Keyboard()
{
    WK_ENTRY_DBG();
    m_qWebView = 0;
    WK_EXIT_DBG();
}

void Keyboard::show(const QWebElement& focusElement, EvoWebViewBase* webView)
{
    WK_ENTRY_DBG();

    m_qWebView = webView;
    m_browser.m_focusedElement = focusElement;
    setFocus();
    QWebView::show();

    WK_EXIT_DBG();
}

void Keyboard::hide()
{
    WK_ENTRY_DBG();

    m_browser.m_focusedElement = QWebElement();
    clearFocus();
    QWebView::hide();

    if (m_qWebView) {
        m_qWebView->setFocus();
    }

    WK_EXIT_DBG();
}

void Keyboard::hideKeyBoard()
{
    WK_ENTRY_DBG();
    
    // Reset browser object for default values
    m_browser.m_focusedElement = QWebElement();
    m_browser.m_language = QLatin1String("eng");

    clearFocus();
    QWebView::hide();

    if (m_qWebView) {
        m_qWebView = 0;
    }

    WK_EXIT_DBG();
}

//slots
void Keyboard::addToWindowObject()
{
    WK_ENTRY_DBG();

    QWebFrame *mainFrame = page()->mainFrame();
    mainFrame->addToJavaScriptWindowObject(QLatin1String("browser"), &m_browser);
    mainFrame->addToJavaScriptWindowObject(QLatin1String("keyboard"), this);

    WK_EXIT_DBG();
}
#ifdef WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES
QVariantMap Keyboard::bounds()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return widgetBounds(this);
}

void Keyboard::setBounds(const QVariantMap& bounds)
{
    WK_ENTRY_DBG();
    setWidgetBounds(this, bounds);
    WK_EXIT_DBG();
}

void Keyboard::setLanguage(const QString language)
{
    WK_ENTRY_DBG();
    m_browser.m_language = language;
    WK_EXIT_DBG();
}
#endif //WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES

void Keyboard::keyPressEvent(QKeyEvent* keyEvent)
{
    WK_ENTRY_DBG();

    QWebView::keyPressEvent(keyEvent);
    if (!keyEvent->isAccepted() && (Qt::Key_Back == keyEvent->key() || Qt::Key_Backspace == keyEvent->key())) {
        // Hide itself.
        hide();
        keyEvent->accept();
    }

    WK_EXIT_DBG();
}

Browser::Browser(Keyboard* keyboard)
    : m_keyboard(keyboard)
    , m_language(QLatin1String("eng"))
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

Browser::~Browser()
{

}

QVariantMap Browser::focusObject()
{
    // JSON object
    QVariantMap focusObj;

    WK_ENTRY_DBG();

    // Is there anyway to get values not using js-eval??. Tried using attribute/hasAttribute of QWebElement, but
    // not working
    focusObj[QLatin1String("value")] = m_focusedElement.evaluateJavaScript(QLatin1String("this.value"));
    focusObj[QLatin1String("type")] = m_focusedElement.evaluateJavaScript(QLatin1String("this.type"));

    WK_EXIT_DBG();
    return focusObj;
}

void Browser::setFocusObject(const QVariantMap& focusObj)
{
    WK_ENTRY_DBG();
    //Here only the 'value' attribute is writtable. Ignore others
    m_focusedElement.evaluateJavaScript(QLatin1String("this.value='")+focusObj[QLatin1String("value")].toString()+QLatin1String("';"));
    WK_EXIT_DBG();
}

QString Browser::location() const
{
    QString url;

    WK_ENTRY_DBG();

    if (m_keyboard->m_qWebView)
        url = m_keyboard->m_qWebView->url().toString();

    WK_EXIT_DBG();
    return url;
}

#ifdef WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES
void Browser::setLocation(const QString& location)
{
    WK_ENTRY_DBG();

    if (m_keyboard->m_qWebView)
        m_keyboard->m_qWebView->setUrl(QUrl(location));

    WK_EXIT_DBG();
}

QString Browser::type() const
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    //FIXME: return correct type. EPG/Portal/DSMCC/..?
    return QString("portal");
}

QVariantMap Browser::bounds()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return widgetBounds(m_keyboard->m_qWebView);
}

void Browser::setBounds(const QVariantMap& bounds)
{
    WK_ENTRY_DBG();
    setWidgetBounds(m_keyboard->m_qWebView, bounds);
    WK_EXIT_DBG();
}
#endif

}

#include "moc_keyboard.cpp"
