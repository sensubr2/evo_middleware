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
*  Task/Module Name    :  QT Browser Utils
*  File Name           :  EvoWebPlugin.h
*  Author              :  ArunPrasad R
*
*  Description         :  Portion of the code is copied from WebKit/Source/WebKit/qt/examples/platformplugin.
*
******************************************************************************/

#ifndef EVOWEBPLUGIN_H
#define EVOWEBPLUGIN_H

#include <QWidget>
#include <QDialog>

#include "qwebkitplatformplugin.h"

class QListWidgetItem;
class QListWidget;

namespace Cisco {

class WebPopup;

class Popup : public QDialog {
    Q_OBJECT
    friend class WebPopup;
public:
    Popup(const QWebSelectData& webSelectData) : m_data(webSelectData) { setModal(true); }
    void accept();

Q_SIGNAL
    void itemClicked(int idx);

protected Q_SLOTS:
    void onItemSelected(QListWidgetItem* item);

protected:
    void populateList();
    bool eventFilter(QObject *object, QEvent *event);

    const QWebSelectData& m_data;
    QListWidget* m_list;
};

// This class can be removed, but keeping it will be good in-case WebKit delegates multiselection popup to
// plugin in future.
class SingleSelectionPopup : public Popup {
public:
    SingleSelectionPopup(const QWebSelectData& webSelectData);
};

class WebPopup : public QWebSelectMethod {
    Q_OBJECT
public:
    WebPopup(QWidget* webPopupParent);
    ~WebPopup();

    virtual void show(const QWebSelectData& data);
    virtual void hide();
    virtual void setGeometry(const QRect& r) { m_geometry = r; }
    virtual void setFont(const QFont& font) { m_font = font; }
    void adjustGeometry();

private:
    Q_SLOT void popupClosed();
    Q_SLOT void itemClicked(int idx);
    Q_SLOT void popupWidgetDestroyed();

    Popup* m_popup;
    QRect m_geometry;
    QFont m_font;
    QWidget* m_popupParentWidget;
    Popup* createPopup(const QWebSelectData& data);
};

class EvoWebPlugin : public QObject, public QWebKitPlatformPlugin
{
    Q_OBJECT
    Q_INTERFACES(QWebKitPlatformPlugin)
public:
    virtual bool supportsExtension(Extension extension) const;
    virtual QObject* createExtension(Extension extension, QObject* parentObject = 0) const;
};
}

using Cisco::EvoWebPlugin;
#endif // EVOWEBPLUGIN_H
