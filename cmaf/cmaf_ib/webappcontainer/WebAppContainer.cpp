/*
 * Copyright Synamedia, All rights reserved
 */

#include "WebAppContainer.h"
#include "CommonWebView.h"

#include <QCoreApplication>
#include <QJsonParseError>
#include <QJsonDocument>

using namespace cmaf;

const QString URI = "uri";
const QString LAUNCH_INTENT = "http://www.cisco.com/launch";

WebAppContainer::WebAppContainer()
    : WebUserInterface()
{
}

WebAppContainer::~WebAppContainer()
{
}

WebAppContainer::WebAppContainer(const WebAppContainer& other)
    : cmaf::WebUserInterface()
{
    Q_UNUSED(other);
}

void WebAppContainer::onStart()
{

    UserInterface::onStart();

    cmaf::View* view = getView();
    if (view) {
        Intent receivedIntent = getReceivedIntentContent();
        qDebug() << "receivedIntent.getIntentAction(): " << receivedIntent.getIntentAction();
        UserInterfaceInfo uiInfo = getUserInterfaceInfo();
        if (!receivedIntent.getIntentAction().isEmpty() && !receivedIntent.getIntentAction().isNull()) {
            onStartImpl(view, uiInfo.getUrl(), true, getIntentInfo(receivedIntent).getHref());
        } else {
            onStartImpl(view, uiInfo.getUrl());
        }
    }


//    if (m_view) {
//        m_view->setFocus();
//    }
}

void WebAppContainer::onStop()
{
    UserInterface::onStop();
}

QUrl WebAppContainer::onStartImpl(cmaf::View* webview, const QUrl& packageInfoUrl, bool receivedIntent, const QString& href)
{
    Q_UNUSED(packageInfoUrl);
    Q_UNUSED(href);

    qDebug() << "WebAppContainer::onStartImpl()";

    QUrl currentUrl;
    if (receivedIntent) {

        // for store to launch a webapp by passing webapp url
        Intent tempIntent = getReceivedIntentContent();
        qDebug() << "WebAppContainer::onStartImpl - action: " << tempIntent.getIntentAction();

        if (tempIntent.getIntentAction() == QString(LAUNCH_INTENT)) {
            qDebug() << "WebAppContainer::onStartImpl - www.cisco.com/launch";

                if (tempIntent.isValid()) {
                    qDebug() << "WebAppContainer::handleIntent - recieved intent is valid";
                    static_cast<cmaf::CommonWebView*>(webview)->handleIntent(tempIntent) ;
                } else {
                    qDebug() << "WebAppContainer::handleIntent - received intent is invalid";
                }
        }
    }
    return currentUrl;
}
