/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef WEBAPPCONTAINER_H
#define WEBAPPCONTAINER_H

#include "WebUserInterface.h"

#include "View.h"


class WebAppContainer : public cmaf::WebUserInterface
{
    Q_OBJECT

public:
    WebAppContainer();
    WebAppContainer(const WebAppContainer& other);
    virtual ~WebAppContainer();
    virtual void onStart();
    virtual void onStop();

private:
    virtual QUrl onStartImpl(cmaf::View* webview, const QUrl& packageInfoUrl, bool receivedIntent = false, const QString& href = QString());
};

#endif // WEBAPPCONTAINER_H
