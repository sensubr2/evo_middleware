/*
* Copyright (c) Synamedia Limited 2019
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
* ============================
* AFMUserInterface CPP
* ============================
* AFM stands for AppFrameworkManager. This class interacts with AppFrameworkManager Task to create, start, stop and destroy the Pre-Integrated OTT Apps
* Using AFM view.
*/

#include "AFMUserInterface.h"
#include "UserInterfaceInfo.h"
#include "View.h"
#include "AFMView.h"
#include "AFMDBusServer.h"
#include "IntentResponse.h"
namespace cmaf_appframeworkmgr
{

//
// AFMUserInterface
//
AFMUserInterface::AFMUserInterface()
    : UserInterface(), afm_view(NULL)
{
    qDebug() << "AFMUserInterface::AFMUserInterface() constructed";

#ifdef MERGE_CMAF_SERVICES
    qDebug() << "AFMUserInterface::AFMUserInterface() calling new SDLM_Service()";
    sdlm = new SDLM_Service();
    qDebug() << "downloader:: " << sdlm;
    qDebug() << "AFMUserInterface::AFMUserInterface() calling new Logging_Service()";
    logger = new Logging_Service();
    qDebug() << "logger:: " << logger;
#endif
    qDebug() << "AFMUserInterface::AFMUserInterface() constructor done";
}

AFMUserInterface::AFMUserInterface(const AFMUserInterface &proxy)
    : UserInterface(proxy), afm_view(NULL)
#ifdef MERGE_CMAF_SERVICES
      ,sdlm(NULL), logger(NULL)
#endif
{
}

AFMUserInterface::~AFMUserInterface()
{
    qDebug() << " AFMUserInterface::~~AFMUserInterface() destructing...";

#ifdef MERGE_CMAF_SERVICES
    if(NULL != sdlm) {
        delete sdlm;
        sdlm = NULL;
    }
    if(NULL != logger) {
        delete logger;
        logger = NULL;
    }
#endif
}

void AFMUserInterface::onCreate()
{
    qDebug() << " AFMUserInterface::onCreate";
    UserInterface::onCreate();
    AFMView *appView = static_cast<AFMView*>(getView());
    if (appView)
    {
        appView->create();
#ifdef MERGE_CMAF_SERVICES
        if(NULL != sdlm) {
            qDebug() << "AFMUserInterface::onCreate calling downloader->onStart()";
            sdlm->onStart();
        }
        if(NULL != logger) {
            qDebug() << "AFMUserInterface::onCreate calling logger->onStart()";
            logger->onStart();
        }
#endif
    }
    else
    {
        qWarning() << "AFMUserInterface::onCreate:: view creation failed";
    }
}

void AFMUserInterface::onStart()
{
    Intent intentRequestor              = getReceivedIntentContent();
    AFMDBusServer*  pAFMDBusServer      = AFMDBusServer::getInstance();
    AFMRPCClient* pAFMRPCClient         = AFMRPCClient::getInstance();

    qDebug() << " AFMUserInterface::onStart";

    handleIntent();
    UserInterface::onStart();
    /* In Bootup AFM is started only as background UI Application. Only during OTT App Launch AFM will be in Active State. */
    /* During OTT App Launch, intent will be raised by epgappProxy and during Bootup Sequence it will be raised by AppSequencer. */
    /* So if the getClientFullyQualifiedName is Empty[during Bootup] dont set the AFM state. */
    if(!intentRequestor.getClientFullyQualifiedName().isEmpty())
    {
        if (NULL != pAFMDBusServer)
        {
            qDebug() << "onStart::setAFMState as "<<AFM_STATE_STATUS_STARTED <<"by"<<intentRequestor.getClientFullyQualifiedName();
            pAFMDBusServer->setAFMState(AFM_STATE_STATUS_STARTED);
        }
        else
        {
            qDebug() << "Failed to Create AFMDBusServer Instance";
        }

        if (NULL != pAFMRPCClient)
        {
            /* Set App focus state as (true) running to Apengine via AppEngine RPC Client */
            qDebug() << "onStart::setOTTAppFocusState as true - app is running";
            pAFMRPCClient->setOTTAppFocusState(true);
        }
        else
        {
            qDebug() << "Failed to Create AFMRPCClient Instance";
        }
    }
    else
    {
        qDebug() << "intent Requestor Client Name is EMPTY ";
    }
}

void AFMUserInterface::onStop()
{
    AFMDBusServer*  pAFMDBusServer      = AFMDBusServer::getInstance();
    AFMRPCClient* pAFMRPCClient         = AFMRPCClient::getInstance();
    qDebug() << " AFMUserInterface::onStop";
    UserInterface::onStop();
    AFMView * appView = static_cast<AFMView*>(getView());

    if (NULL != pAFMDBusServer)
    {
        qDebug() << "onStop::setAFMState "<<AFM_STATE_STATUS_STOPPED;
        pAFMDBusServer->setAFMState(AFM_STATE_STATUS_STOPPED);
    }
    else
    {
        qDebug() << "Failed to Create AFMDBusServer Instance";
    }

    if (NULL != pAFMRPCClient)
    {
        /* Set App focus state as (false) not running to Apengine via AppEngine RPC Client */
        qDebug() << "onStop::setOTTAppFocusState as false - app is not running";
        pAFMRPCClient->setOTTAppFocusState(false);
    }
    else
    {
        qDebug() << "Failed to Create AFMRPCClient Instance";
    }
    if (appView)
    {
        appView->hide();
    }
}

void AFMUserInterface::onDestroy()
{
    qDebug() << "AFMUserInterface::onDestroy ";
    UserInterface::onDestroy();
    AFMView * appView = static_cast<AFMView*>(getView());
    if (appView)
    {
        appView->destroy();
        afm_view = NULL;
    }
#ifdef MERGE_CMAF_SERVICES
    if(NULL != sdlm) {
        qDebug() << "AFMUserInterface::onDestroy calling downloader->onStop() ";
        sdlm->onStop();
    }
    if(NULL != logger) {
        qDebug() << "AFMUserInterface::onDestroy calling logger->onStop() ";
        logger->onStop();
    }
#endif
}

#ifdef MERGE_CMAF_SERVICES
void AFMUserInterface::receive(const QString &type, const QString &senderName, const QString &string1, const QString &string2)
{
    qDebug() << "AFMUserInterface::receive" << "type::" <<type << "senderName:" << senderName << "string1:" << string1
         <<"string2"  << string2;
    if(NULL != sdlm) {
        sdlm->receive(type, senderName, string1, string2);
    }
}
#endif

bool AFMUserInterface::handleIntent()
{
    Intent receivedIntent = getReceivedIntentContent();
    AFMView *appView = static_cast<AFMView*>(getView());
    bool retVal = false;
    IntentResponse intentResp = IntentResponse();

    if(appView)
    {
        if (!receivedIntent.getIntentAction().isEmpty() && !receivedIntent.getIntentData().isNull())
        {
            qDebug() << "AFMUserInterface::handleIntent: receivedIntent.getIntentAction(): "
                     << receivedIntent.getIntentAction();
            retVal = appView->handleIntent(receivedIntent);
        }
        else
        {
             qWarning() << "Intent is not valid"; //return false;
             if(!receivedIntent.getClientFullyQualifiedName().isEmpty())
             {
                 intentResp.setIntentStatus(AFM_INTENT_STATUS_JSON_VALUE_FAILED);
                 intentResp.setExitAction(AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT);
                 qDebug() << "Calling intentResp.sendResponse with status: "
                          << AFM_INTENT_STATUS_JSON_VALUE_FAILED << " and action: "
                          << AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
                 intentResp.sendResponse(receivedIntent, false);
             }
             else
             {
                 qWarning() << "AFMUserInterface::handleIntent Intent Invalid";
             }
        }
    }
    else
    {
        qWarning() << "view is not created for this UI"; //return false
        if(!receivedIntent.getClientFullyQualifiedName().isEmpty())
        {
            intentResp.setIntentStatus(AFM_INTENT_STATUS_JSON_VALUE_FAILED);
            intentResp.setExitAction(AFM_INTENT_EXIT_ACTION_JSON_VALUE_AFM_UNINIT);
            qDebug() << "Calling intentResp.sendResponse with status: "
                     << AFM_INTENT_STATUS_JSON_VALUE_FAILED << " and action: "
                     << AFM_INTENT_EXIT_ACTION_JSON_VALUE_AFM_UNINIT;
            intentResp.sendResponse(receivedIntent, false);
        }
        else
        {
            qWarning() << "AFMUserInterface::handleIntent Intent Invalid";
        }
    }
    return retVal;
}

IntentInfo AFMUserInterface::getIntentInfo(Intent& receivedIntent)
{
    QString receivedAction = receivedIntent.getIntentAction();
    IntentInfo intentData;

    QList<IntentInfo> intentList = getUserInterfaceInfo().getIntents();
    qDebug() <<"AFMUserInterface::getIntentInfo() called";

    foreach (IntentInfo intent, intentList)
    {
        if (intent.getAction().compare(receivedAction) == 0)
        {
            intentData = intent;
            break;
        }
    }
    return intentData;
}

View* AFMUserInterface::buildView()
{
    qDebug() <<"AFMUserInterface::buildView() called";
    if ( ! getView())
    {
        qDebug() << "AFMUserInterface::buildView : "<< getUserInterfaceInfo().getCanonicalId();
        afm_view = new AFMView(getUserInterfaceInfo().getCanonicalId());
    }
    else
    {
        qDebug() << "AFMUserInterface::buildView : "<< getUserInterfaceInfo().getCanonicalId() << "ALREADY EXISTS";
    }
    return getView();
}

View* AFMUserInterface::getView()
{
    qDebug()<<"AFMUserInterface::getView called";
    return afm_view;
}

} // namespace cmaf_appframeworkmgr
