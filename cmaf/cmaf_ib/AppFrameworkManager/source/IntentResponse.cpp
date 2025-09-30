/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */

/*
 *====================
 * IntentReponse.cpp
 *====================
 * This module provides intent response functionality. The Intent Response include
 * fields like Status of Intent, Action that triggered exit of ongoing Intent,
 * key number, in case exit action is triggered by Keys 0-9, sender of Intent Response.
 */

#include "IntentResponse.h"
#include "cmaflogger.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonValue>


namespace cmaf_appframeworkmgr
{
/**
 * @brief IntentResponse, provides intent response functionality used by App Framework Mgr Interfaces / Modules.
 * The Intent Response include fields like Status of Intent, Action that triggered exit of ongoing Intent,
 * key number, in case exit action is triggered by Keys 0-9, sender of Intent Response.
 */

IntentResponse::IntentResponse():
                m_keyNumber(AFM_KEY_NUMBER_INVALID),
                m_sender(AFM_INTENT_RESPONSE_SENDER_JSON_VALUE_AFM)
{
    m_status = QString();
    m_action = QString();
    m_intentAction = QString();
    m_VCExitActionInfo  = QString();
}

IntentResponse::IntentResponse(QString status, QString action):
                m_status(status),
                m_action(action),
                m_keyNumber(AFM_KEY_NUMBER_INVALID),
                m_VCExitActionInfo(""),
                m_sender(AFM_INTENT_RESPONSE_SENDER_JSON_VALUE_AFM),
                m_intentAction("")
{
}


IntentResponse::IntentResponse(QString status, QString action,
                                     int keyNumber):
                m_status(status),
                m_action(action),
                m_keyNumber(keyNumber),
                m_VCExitActionInfo(""),
                m_sender(AFM_INTENT_RESPONSE_SENDER_JSON_VALUE_AFM),
                m_intentAction("")
{
}

IntentResponse::IntentResponse(const IntentResponse& other):
      QObject(other.parent()),
      m_status(other.m_status),
      m_action(other.m_action),
      m_keyNumber(other.m_keyNumber),
      m_VCExitActionInfo(other.m_VCExitActionInfo),
      m_sender(other.m_sender),
      m_intentAction(other.m_intentAction)
{
}


IntentResponse::~IntentResponse()
{
}


/**
 * @brief setIntentStatus, sets Intent Status.
 * @param intentStatus - Status of Intent to be set.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status IntentResponse::setIntentStatus(QString intentStatus)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;  //Status of the Set Intent Response

    if (true == intentStatus.isEmpty())
    {
        qWarning() << "Invalid Intent Status:" << intentStatus;
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        m_status = intentStatus;
        qInfo() << "Intent Status Updated. Status:" << intentStatus;
    }

    return retStatus;
}


/**
 * @brief setIntentStatus, sets recent Apps Intent Action.
 * @param intentAction - Status of Intent to be set.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status IntentResponse::setIntentAction(QString intentAction)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;  //Status of the Set Intent Response

    if (true == intentAction.isEmpty())
    {
        qWarning() << "Invalid Intent Action : " << intentAction;
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        m_intentAction = intentAction;
        qInfo() << "Intent Action Updated : " << intentAction;
    }

    return retStatus;
}


/**
 * @brief setExitAction, sets Action Details which trigerred the exit of Intent.
 * @param exitAction - action which trigerred the exit of Intent.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status IntentResponse::setExitAction(QString exitAction)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;  //Status of the called API's

    if (true == exitAction.isEmpty())
    {
        qWarning() << "Invalid Intent Exit Action. Exit Action:" << exitAction;
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        m_action = exitAction;
        qInfo() << "Intent Exit Action Updated. Exit Action:" << exitAction;
    }

    return retStatus;
}


/**
 * @brief setExitActionDetails, sets Action Details which trigerred the exit of Intent.
 * @param exitKeyNumber - Value of the Key, in case action is triggered by Keys 0-9.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status IntentResponse::setExitActionDetails(int exitKeyNumber)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;  //Status of the called API's

    if ((AFM_KEY_NUMBER_INVALID >= exitKeyNumber) ||
        (AFM_KEY_NUMBER_MAX <= exitKeyNumber))
    {
        qWarning() << "Invalid Intent Exit Action Details. Exit Key Number:" << exitKeyNumber;
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        m_keyNumber = exitKeyNumber;
        qInfo() << "Intent Exit Action Details Updated. Exit Key Number:" << exitKeyNumber;
    }

    return retStatus;
}

/**
 * @brief setExitActionDetails, sets Action Details which trigerred the exit of Intent.
 * @param vcExitEventInfo - action info for VC event
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status IntentResponse::setExitActionDetails(QString vcExitEventInfo)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;  //Status of the called API's

    if (true == vcExitEventInfo.isEmpty())
    {
        qWarning() << "Empty Intent Exit Action Details. VC Exit Event Info:" << vcExitEventInfo;
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        m_VCExitActionInfo = vcExitEventInfo;
        qInfo() << "Intent Exit Action Details Updated. VC Exit Event Info:" << m_VCExitActionInfo;
    }

    return retStatus;
}

/**
 * @brief getMatchingExitAction() Returns Matching Exit Action for the given App Exit Reason.
 * @param appExitReason - value of xapp Exit Reason.
 * @return Returns Matching Exit Action on Success & Empty String on failure.
 */
QString IntentResponse::getMatchingExitAction(const eAFM_ExitReason appExitReason)
{
    QString exitAction = QString();   //Return Status of this API

    qTrace() << "AppExitReason: " << appExitReason;

    /* Check if exit Reason is a valid Pre-Integrated OTT App Exit Reason */
    switch (appExitReason)
    {
        case AFM_APP_EXIT_REASON_RESERVED:
        case AFM_APP_EXIT_REASON_USER_KILL:
        case AFM_APP_EXIT_REASON_LOW_POWER_STANDBY:
        case AFM_APP_EXIT_REASON_SCREENSAVER:
        case AFM_APP_EXIT_REASON_SHUTDOWN:
        case AFM_APP_EXIT_REASON_LOW_RESOURCE:
        case AFM_APP_EXIT_REASON_CRITICAL_SYSTEM_EXIT:
        case AFM_APP_EXIT_REASON_EX_SOFTWARE:
        case AFM_APP_EXIT_REASON_EX_TEMPFAIL:
        {
            exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_APP_EXIT;
            qInfo() << "ExitAction for ExitReason:" << appExitReason
                    << " is " << exitAction;
            break;
        }
        case AFM_APP_EXIT_REASON_USER_NAV:
        {
            exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_USER_EXIT;
            qInfo() << "ExitAction for ExitReason:" << appExitReason
                    << " is " << exitAction;
            break;
        }
        case AFM_APP_EXIT_REASON_DIAL_STOP:
        {
            exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_DIAL_STOP;
            qInfo() << "ExitAction for ExitReason:" << appExitReason
                    << " is " << exitAction;
            break;
        }
        case AFM_APP_EXIT_REASON_UNKNOWN_EXIT:
        {
            exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_UNKNOWN_EXIT;
            qInfo() << "ExitAction for ExitReason:" << appExitReason
                    << " is " << exitAction;
            break;
        }

        case AFM_APP_EXIT_REASON_VOICE_ASSISTANCE_REQUEST:
        {
            exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_VOICE_CONTROLLER_EXIT_REQUEST;
            qInfo() << "ExitAction for ExitReason:" << appExitReason
                    << " is " << exitAction;
            break;
        }

        default:
        {
            qWarning() << "AppExitReason:" << appExitReason << " is invalid";
        }
        break;
    }

    return exitAction;
}


/**
 * @brief sendResponse, sends Intent Response.
 * @param Intent - Intent to which reponse is sent.
 * @param isIntentPassed - Flag indicates intent is passed or failed.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status IntentResponse::sendResponse(Intent intentInfo, bool isIntentPassed)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;  //Status of the called API's

    do
    {
        /* Validate the Intent */
        if (false == intentInfo.isValid())
        {
            qWarning() << "Invalid Intent passed."
                       << "isValid:" << intentInfo.isValid();
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Validate Intent Client's Fully Qualified Name. Do not Send Intent Response,
           If Intent Client Name is Empty or If it is other than epgapp/EpgAppProxy */
        if ((true == intentInfo.getClientFullyQualifiedName().isEmpty()) ||
            (0 != QString::compare(intentInfo.getClientFullyQualifiedName(),
                                   AFM_INTENT_CLIENT_QUALIFIED_NAME_FOR_EPGAPP,
                                   Qt::CaseSensitive)))
        {
            qWarning() << "Invalid Intent Client's Fully Qualified Name:"
                       << intentInfo.getClientFullyQualifiedName();
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        qInfo() << "Valid Intent Client's Fully Qualified Name:"
                << intentInfo.getClientFullyQualifiedName();

        /* Validate Intent Status */
        if (true == m_status.isEmpty())
        {
            qWarning() << "Invalid Intent Status:" << m_status;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Validate Exit Action */
        if (true == m_action.isEmpty())
        {
            qWarning() << "Invalid Exit Action :" << m_action;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Validate Exit Action Key Number */
        /* Key Number should be set, if exit action is triggered by Number Keys(0-9) */
        int isNumberKeyAction = QString::compare(QString(AFM_INTENT_EXIT_ACTION_JSON_VALUE_NUMBER_KEY),
                                                m_action, Qt::CaseSensitive);
        /* Validate Exit Action VC Event */
        int isVCExitAction = QString::compare(QString(AFM_INTENT_EXIT_ACTION_JSON_VALUE_VOICE_CONTROLLER_EXIT_REQUEST),
                                                m_action, Qt::CaseSensitive);

        if ((0 == isNumberKeyAction) &&
            ((AFM_KEY_NUMBER_INVALID >= m_keyNumber) ||
             (AFM_KEY_NUMBER_MAX <= m_keyNumber)))
        {
            qWarning() << "Invalid Exit Key Number:" << m_keyNumber;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Update Intent Status */
        qInfo() << "Intent Status:" << m_status;

        QJsonObject intentResultJson = QJsonObject();
        intentResultJson.insert(AFM_INTENT_STATUS_JSON_HEADER, QJsonValue(m_status));

        /* Append Exit Action Details to Intent Response */
        qInfo() << "Intent Response Exit Action:" << m_action;
        intentResultJson.insert(AFM_INTENT_EXIT_ACTION_JSON_HEADER, QJsonValue(m_action));

        /* Append Exit Key Number to Intent Response, only if Action is "NUMBER_KEY" */
        if (0 == isNumberKeyAction)
        {
            qInfo() << "Intent Response Exit Key Number:" << m_keyNumber;
            intentResultJson.insert(AFM_INTENT_EXIT_ACTION_KEY_NUMBER_JSON_HEADER, QJsonValue(m_keyNumber));
        }
        else if (0 == isVCExitAction )
        {
            qInfo() << "Intent Response VC Exit event Metadata" << m_VCExitActionInfo;
            intentResultJson.insert(AFM_INTENT_EXIT_ACTION_KEY_VCEVENTINFO_JSON_HEADER, QJsonValue(m_VCExitActionInfo));
        }

        /* Append Sender Details to Intent Response. Here Sender is AFM */
        qInfo() << "Intent Response Sender Info:" << m_sender;
        intentResultJson.insert(AFM_INTENT_RESPONSE_SENDER_JSON_HEADER, QJsonValue(m_sender));

        /* Append Sender Details to Intent Response. Here current App intent action */
        qInfo() << "Intent Response Sender Info, intent:" << m_intentAction;
        intentResultJson.insert(AFM_INTENT_RESPONSE_SENDER_JSON_VALUE_INTENT_ACTION, QJsonValue(m_intentAction));

        /* Convert Json data to String Message */
        QJsonDocument intentResultJsonDoc = QJsonDocument(intentResultJson);
        QString intentResult = QString(intentResultJsonDoc.toJson(QJsonDocument::Compact));

        if (true == intentResult.isEmpty())
        {
            qWarning() << "Failed to form Intent Response";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Send Intent Result */
        if (true == isIntentPassed)
        {
            intentInfo.postResult(intentResult);
        }
        else
        {
            intentInfo.postFailure(intentResult);
        }
    } while (0);

    return retStatus;
}


/**
 * @brief clearResponse, clears Intent Response.
 * @return None
 */
void IntentResponse::clearResponse()
{
    m_status.clear();
    m_action.clear();
    m_keyNumber = AFM_KEY_NUMBER_INVALID;
    m_sender.clear();
    m_intentAction.clear();
    m_VCExitActionInfo.clear();
    return;
}

}

/* IntentResponse.cpp */
