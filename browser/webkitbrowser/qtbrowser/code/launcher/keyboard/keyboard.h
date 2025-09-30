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
 *  File Name           :  keyboard.h
 *  Author              :  
 *
 *  Description         : QT Browser Virtual Keyboard
 *
 ******************************************************************************/

#ifndef _KEYBOARD_H
#define _KEYBOARD_H

#include <QObject>
#include <QWebView>
#include <QWebPage>
#include <QWebElement>
#include <QVariantMap>
#include <QVariant>
#include <QUrl>
#include <QString>
#include <QKeyEvent>

#include "webview.h"
#include "EvoGraphicsWebView.h"

/** Container of window.browser*/
namespace NDS {

class Keyboard;
class Browser;

// Nested MOC not supported by Qt. Actually Browser class should be inside Keyboard class. To achieve
// the same Browser,~Browser is scoped as private, so friend Keyboard can create & destroy this.
class Browser : public QObject {
    friend class Keyboard;
    Q_OBJECT
    /** Container for window.browser.focus
     * window.browser.focus.text : Focused element's current text value
     * window.browser.focus.type : Focused element's type.{password,text,e-mail,data,search,..}
     * window.browser.language : Get Browser's language code
     **/
    Q_PROPERTY(QVariantMap focus READ focusObject WRITE setFocusObject)
    /** To change the location */
    Q_PROPERTY(QString location READ location)
    /** To get the type of the Browser */
#ifdef WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES
    Q_PROPERTY(QString type READ type)
    /** To get the contained QWebView's geometry*/
    Q_PROPERTY(QVariantMap bounds READ bounds WRITE setBounds)
    /** To get the language of epg*/
    Q_PROPERTY(QString language READ language)
#endif //WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES
public:
    QVariantMap focusObject();
    void setFocusObject(const QVariantMap&);
    QString location() const;
#ifdef WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES
    void setLocation(const QString&);
    QString type() const;
    QVariantMap bounds();
    void setBounds(const QVariantMap&);
    inline QString language() const {return m_language;};
#endif //WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES
private:
    Browser(Keyboard*);
    ~Browser();    
    /** Valid when keyboard is in visible state. Will be invalidated when it hides*/
    QWebElement m_focusedElement;
    Keyboard* m_keyboard;
    QString m_language;
};

class Keyboard : public QWebView {
    friend class Browser;
    Q_OBJECT
    // TODO: In future if needed to control from keyboard, enable this
#ifdef WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES
    Q_PROPERTY(QVariantMap bounds READ bounds WRITE setBounds)
#endif //WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES    

public:
    /** If you wanted to use your own WebPage create & pass.Incase wanted to apply more configurations get the settings &
     * apply it your self.
     **/
    Keyboard(QWidget* keyBoardParent = 0, QWebPage* webPage = 0);
    ~Keyboard();
    void show(const QWebElement& focusElement, EvoWebViewBase* webView);
    Q_INVOKABLE void hide();
#ifdef WEBKIT_VIRTUAL_KEYBOARD_EXTENDED_FEATURES    
    QVariantMap bounds();
    void setBounds(const QVariantMap&);
    /** Takes language code as arg. eg en,ta,*/
    void setLanguage(const QString);
#endif
    void hideKeyBoard();

protected:
    void keyPressEvent(QKeyEvent*);

private Q_SLOTS:
    void addToWindowObject();
private:
    Browser m_browser;
    QWebPage* m_page;
    EvoWebViewBase* m_qWebView;    
};
}

using NDS::Keyboard;
#endif // _KEYBOARD_H
