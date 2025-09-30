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
*  File Name           :  EvoWebPlugin.cpp
*  Author              :  ArunPrasad R
*
*  Description         :  Portion of the code is copied from WebKit/Source/WebKit/qt/examples/platformplugin.
*
******************************************************************************/
#include <QEvent>
#include <QKeyEvent>
#include <QListWidget>
#include <QListWidgetItem>
#include <QtPlugin>
#include <QFontMetrics>

#include "wkcommon.h"
#include "wkdebug.h"

#include "EvoWebPlugin.h"

#define WK_DBG(x) WK_WEBPLUGIN_DBG(x)

namespace Cisco {

void Popup::populateList()
{
    QListWidgetItem* listItem;
    for (int i = 0; i < m_data.itemCount(); ++i) {
        if (m_data.itemType(i) == QWebSelectData::Option) {
            listItem = new QListWidgetItem(m_data.itemText(i));
            m_list->addItem(listItem);
            if (m_data.itemIsSelected(i)) {
                m_list->setCurrentRow(i, QItemSelectionModel::Select);
            }
        } else if (m_data.itemType(i) == QWebSelectData::Group) {
            // select element can have logical grouping, refer below link for more info,
            // Refer http://www.w3schools.com/tags/tryit.asp?filename=tryhtml_optgroup.
            listItem = new QListWidgetItem(m_data.itemText(i));
            m_list->addItem(listItem);
            listItem->setSelected(false);
            listItem->setFlags(Qt::NoItemFlags);
        }
    }

    connect(m_list, SIGNAL(itemActivated(QListWidgetItem*)), this, SLOT(onItemSelected(QListWidgetItem*)));
    // Install Event Filer to handle Key_Backspace to quit from the popup.
    m_list->installEventFilter(this);
}

void Popup::accept()
{
    // Calling QDialog::accept() directly will invoke parentWidget's focusNextPrevChild() function to activate it,
    // but in our case parentWidget is QWebView, so calling focusNextPrevChild() will leads to generation of TAB
    // key to move the focus in DOM elements. But it is not needed for us. To avoid that behaviour gain the focus to
    // parentWidget so that QDialog::accept() never calls focusNextPrevChild().
    // (Refer QWebPage::focusNextPrevChild() for more info.)
    parentWidget()->setFocus();
    QDialog::accept();
}

bool Popup::eventFilter(QObject *object, QEvent *eventRecieved)
{
    bool isAccepted = false;
    if (object == m_list) {
        if (eventRecieved->type() == QEvent::KeyPress) {
            QKeyEvent *keyEvent = static_cast<QKeyEvent *>(eventRecieved);
            if (keyEvent->key() == Qt::Key_Backspace || keyEvent->key() == Qt::Key_Back) {
                isAccepted = true;
                // Quit from QDialog.
                accept();
            }
        }
    }

    if (!isAccepted) {
        isAccepted = QDialog::eventFilter(object, eventRecieved);
    }

    return isAccepted;
}

void Popup::onItemSelected(QListWidgetItem* item)
{
    if (item->flags() != Qt::NoItemFlags)
        emit itemClicked(m_list->row(item));

    accept();
}

WebPopup::WebPopup(QWidget* webPopupParent)
    : m_popup(0)
    , m_popupParentWidget(webPopupParent)
{

}

WebPopup::~WebPopup()
{
    if (m_popup)
        m_popup->deleteLater();
}

void WebPopup::popupWidgetDestroyed()
{
    m_popup = 0;
}

Popup* WebPopup::createPopup(const QWebSelectData& data)
{
    Popup* result = new SingleSelectionPopup(data);
    connect(result, SIGNAL(finished(int)), this, SLOT(popupClosed()));
    connect(result, SIGNAL(itemClicked(int)), this, SLOT(itemClicked(int)));
    connect(result, SIGNAL(destroyed()), this, SLOT(popupWidgetDestroyed()));
    result->setParent(m_popupParentWidget);
    return result;
}

void WebPopup::adjustGeometry()
{
    if (!m_popupParentWidget)
        return;

    // Don't use the height from WebKit, because it points to
    // the non-populated widget's height.
    QRect parentGeometry = m_popupParentWidget->geometry();
    // Each item size measured as current active font's max height + descent().
    // Refer http://en.wikipedia.org/wiki/Typeface for more info.
    QFontMetrics fm(m_font);
    const int singleItemHeight = fm.height() + fm.descent();
    const int maxViewPortVisibleItemCount = parentGeometry.height() / singleItemHeight;
    const int visibleItemCount = (m_popup->m_list->count() > maxViewPortVisibleItemCount) ? maxViewPortVisibleItemCount : m_popup->m_list->count();

    m_geometry.setHeight((visibleItemCount * singleItemHeight) - fm.descent());

    // If Popup is outside the screen move back to visible area.
    const int yDrift = (m_geometry.y() + m_geometry.height()) - (parentGeometry.y() + parentGeometry.height());
    if (yDrift > 0) {
        m_geometry.moveTop(m_geometry.y() - yDrift);
    }
}

void WebPopup::show(const QWebSelectData& data)
{
    if (m_popup)
        return;

    m_popup = createPopup(data);
    // Use the font info provided by WebKit.
    m_popup->m_list->setFont(m_font);
    m_popup->show();
    // Gain focus to Popup & QListWidget inside Popup to
    // make it accessible from Keyboard/Remote.
    m_popup->setFocus();
    m_popup->activateWindow();
    m_popup->m_list->setFocus();

    // Adjust m_geometry properly.
    adjustGeometry();
    m_popup->setGeometry(m_geometry);
    // It is a widget part of PopupMenu(QDialogue), so geometry
    // should be absolute to its parent.
    m_popup->m_list->setGeometry(QRect(QPoint(0,0), m_geometry.size()));
}

void WebPopup::hide()
{
    if (!m_popup)
        return;

    m_popup->close();
}

void WebPopup::popupClosed()
{
    if (!m_popup)
        return;

    m_popup->deleteLater();
    m_popup = 0;
    emit didHide();
}

void WebPopup::itemClicked(int idx)
{
    emit selectItem(idx, true, false);
}

SingleSelectionPopup::SingleSelectionPopup(const QWebSelectData& webSelectData)
    : Popup(webSelectData)
{
    m_list = new QListWidget(this);
    populateList();
}

bool EvoWebPlugin::supportsExtension(Extension extension) const
{
    bool supports = false;
    if (extension == MultipleSelections) {
        supports = true;
    }

    return supports;
}

QObject* EvoWebPlugin::createExtension(Extension extension, QObject* parentObject) const
{
    QObject* object = 0;
    if (extension == MultipleSelections) {
        object = new WebPopup(qobject_cast<QWidget*>(parentObject));
    }

    return object;
}

}

#include "moc_EvoWebPlugin.cpp"
