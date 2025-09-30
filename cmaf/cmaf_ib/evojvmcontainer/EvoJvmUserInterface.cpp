/*
 * Copyright Synamedia, All rights reserved
 */

#include "EvoJvmUserInterface.h"

#include "UserInterfaceInfo.h"
#include "View.h"
#include "EvoJvmView.h"

namespace cmaf_evo_jvm
{

//
// EvoJvmUserInterface
//
EvoJvmUserInterface::EvoJvmUserInterface()
    : UserInterface(), m_view(NULL)
{
    qDebug() << "EvoJvmUserInterface::EvoJvmUserInterface() constructed";
}

EvoJvmUserInterface::EvoJvmUserInterface(const EvoJvmUserInterface &proxy)
    : UserInterface(proxy)
{
}

EvoJvmUserInterface::~EvoJvmUserInterface(){
    qDebug() << "EvoJvmUserInterface::~~EvoJvmUserInterface() destructing....";
}

void EvoJvmUserInterface::onCreate()
{
    qDebug() << "EvoJvmUserInterface::onCreate";
    UserInterface::onCreate();
    EvoJvmView * jvmview = static_cast<EvoJvmView*>(getView());
    if (jvmview) {
        jvmview->create();
    }
    else {
        qWarning() << "EvoJvmUserInterface::onCreate:: view creation failed";
    }
}

void EvoJvmUserInterface::onStart()
{
    handleIntent();
    UserInterface::onStart();
}

void EvoJvmUserInterface::onStop()
{
    UserInterface::onStop();
    EvoJvmView * jvmview = static_cast<EvoJvmView*>(getView());
    if (jvmview) {
        jvmview->hide();
    }
}

void EvoJvmUserInterface::onDestroy()
{
    UserInterface::onDestroy();
    EvoJvmView * jvmview = static_cast<EvoJvmView*>(getView());
    if (jvmview) {
        jvmview->destroy();
        m_view = NULL;
    }
}


bool EvoJvmUserInterface::handleIntent()
{
    Intent receivedIntent = getReceivedIntentContent();
    EvoJvmView *jvmview = static_cast<EvoJvmView*>(getView());
    bool retVal = false;

    if(jvmview) {
        if (!receivedIntent.getIntentAction().isEmpty() && !receivedIntent.getIntentData().isEmpty()) {
            // reset the intent to avoid having the intent being managed multiple times
            qDebug() << "EvoJvmUserInterface::handleIntent: receivedIntent.getIntentAction(): "
                     << receivedIntent.getIntentAction();
            retVal = jvmview->handleIntent(receivedIntent);
        }
        else {
             qWarning() << "Intent is not valid"; //return false;
             if(!receivedIntent.getClientFullyQualifiedName().isEmpty()) {
                 qDebug() << " calling  m_intent.postResult";
                 receivedIntent.postResult("INVALID_INTENT");
             }
             else {
                 qWarning() << "EvoJvmUserInterface::handleIntent Intent Invalid";
             }
        }
    }
    else {
        qWarning() << "view is not created for this UI"; //return false
        if(!receivedIntent.getClientFullyQualifiedName().isEmpty()) {
            qDebug() << " calling  m_intent.postResult";
            receivedIntent.postResult("INVALID_VIEW");
        }
        else {
            qWarning() << "EvoJvmUserInterface::handleIntent Intent Invalid";
        }
    }
    return retVal;

}

IntentInfo EvoJvmUserInterface::getIntentInfo(Intent& receivedIntent)
{
    QString receivedAction = receivedIntent.getIntentAction();

    IntentInfo intentData;
    QList<IntentInfo> intentList = getUserInterfaceInfo().getIntents();
    foreach (IntentInfo intent, intentList) {
        if (intent.getAction().compare(receivedAction) == 0) {
            intentData = intent;
            break;
        }
    }

    return intentData;
}

View* EvoJvmUserInterface::buildView()
{
    qDebug() <<"EvoJvmUserInterface::buildView() called";
    if ( ! getView()) {
        qDebug() << "EvoJvmUserInterface::buildView : "<< getUserInterfaceInfo().getCanonicalId();
        m_view = new EvoJvmView(getUserInterfaceInfo().getCanonicalId());
    }
    else {
        qDebug() << "EvoJvmUserInterface::buildView : "<< getUserInterfaceInfo().getCanonicalId() << "ALREADY EXISTS";
    }
    return getView();
}

View* EvoJvmUserInterface::getView()
{
    qDebug()<<"EvoJvmUserInterface::getView called";
    return m_view;
}


} // namespace cmaf_evo_jvm
