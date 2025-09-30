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


#ifndef __INTENTRESPONSE_H__
#define __INTENTRESPONSE_H__

/*
 *==================
 * IntentReponse.h
 *==================
 * This module provides intent response functionality. The Intent Response include
 * fields like Status of Intent, Action that triggered exit of ongoing Intent,
 * key number, in case exit action is triggered by Keys 0-9, sender of Intent Response.
 */

#include <QObject>
#include "Intent.h"
#include "AFMDefs.h"


/*
 **************************************************************************
 * List of common Macros
 **************************************************************************
 */

/**
 * @brief AFM_INTENT_CLIENT_QUALIFIED_NAME_FOR_EPGAPP, defines Intent Client Fully Qualified Name for EPG App.
 */
#define AFM_INTENT_CLIENT_QUALIFIED_NAME_FOR_EPGAPP                     "epgapp/EpgAppProxy"

/**
 * @brief AFM_INTENT_STATUS_JSON_HEADER, defines Json header for status of Intent.
 */
#define AFM_INTENT_STATUS_JSON_HEADER                                   "status"

/**
 * @brief AFM_INTENT_STATUS_JSON_VALUE_SUCCESS, defines Json value for Intent Status of Success.
 */
#define AFM_INTENT_STATUS_JSON_VALUE_SUCCESS                            "OK"

/**
 * @brief AFM_INTENT_STATUS_JSON_VALUE_FAILED, defines Json value for Intent Status in case of Failure.
 */
#define AFM_INTENT_STATUS_JSON_VALUE_FAILED                             "NOT_OK"

/**
 * @brief AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT, defines Json value for Status in case of Invalid Intent.
 */
#define AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT                     "INVALID_INTENT"

/**
 * @brief AFM_INTENT_STATUS_JSON_VALUE_INVALID_VIEW, defines Json value for Intent Status in case of Invalid View.
 */
#define AFM_INTENT_STATUS_JSON_VALUE_INVALID_VIEW                       "INVALID_VIEW"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_HEADER, defines Json header for action that triggered exit of ongoing Intent.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_HEADER                              "action"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_AFM_INIT, defines Json value for action - AFM Initialized.
 *        This case will come only on boot up, when Intent is raised to Initialize AFM.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_AFM_INIT                      "AFM_INIT"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_AFM_UNINIT, defines Json value for action - AFM UnInitialized.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_AFM_UNINIT                    "AFM_UNINIT"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL, defines Json value for action - Pre-Integrated OTT App Launch Failure.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL         "PIOTT_APP_LAUNCH_FAIL"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_EXIT_FAIL, defines Json value for action - Pre-Integrated OTT App Exit Failure.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_EXIT_FAIL           "PIOTT_APP_EXIT_FAIL"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_APP_EXIT, defines Json value for action - Generic Pre-Integrated OTT App Exit.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_APP_EXIT                      "PIOTT_APP_EXIT"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_USER_EXIT, defines Json value for action - User Navigation.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_USER_EXIT                     "PIOTT_APP_USER_EXIT"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_DIAL_STOP, defines Json value for action - Dial Stop.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_DIAL_STOP                     "DIAL_STOP"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_UNKNOWN_EXIT, defines Json value for action - Unknown Exit.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_UNKNOWN_EXIT                  "PIOTT_APP_CRASHED"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_VOICE_CONTROLLER_EXIT_REQUEST, defines Json value for action - VOICE CONTROLLER Initiated EXIT
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_VOICE_CONTROLLER_EXIT_REQUEST     "VC_EXIT_REQUEST"

/**
 * @brief AFM_INTENT_EXIT_ACTION_JSON_VALUE_NUMBER_KEY, defines Json value for action - Number Key, in case exit action is triggered by Keys 0-9.
 */
#define AFM_INTENT_EXIT_ACTION_JSON_VALUE_NUMBER_KEY                    "NUMBER_KEY"

/**
 * @brief AFM_INTENT_EXIT_ACTION_KEY_NUMBER_JSON_HEADER, defines Json header for key number, in case exit action is triggered by Keys 0-9.
 */
#define AFM_INTENT_EXIT_ACTION_KEY_NUMBER_JSON_HEADER                   "number"

/**
 * @brief AFM_INTENT_EXIT_ACTION_KEY_NUMBER_JSON_HEADER, defines Json header for key vcEventInfo
 */
#define AFM_INTENT_EXIT_ACTION_KEY_VCEVENTINFO_JSON_HEADER              "vcActionInfo"

/**
 * @brief AFM_INTENT_RESPONSE_SENDER_JSON_HEADER, defines Json header for sender of Intent Response.
 */
#define AFM_INTENT_RESPONSE_SENDER_JSON_HEADER                          "sender"

/**
 * @brief AFM_INTENT_RESPONSE_SENDER_JSON_VALUE_AFM, defines Json value for sender for App Framework Manager Module.
 */
#define AFM_INTENT_RESPONSE_SENDER_JSON_VALUE_AFM                       "AFM"

/**
 * @brief AFM_INTENT_RESPONSE_SENDER_JSON_VALUE_AFM, defines Json value for sender for App Framework Manager Module.
 */
#define AFM_INTENT_RESPONSE_SENDER_JSON_VALUE_INTENT_ACTION             "intentAction"


namespace cmaf_appframeworkmgr
{

using namespace cmaf;

/**
 * @brief IntentResponse, provides intent response functionality used by App Framework Mgr Interfaces / Modules.
 * The Intent Response include fields like Status of Intent, Action that triggered exit of ongoing Intent,
 * key number, in case exit action is triggered by Keys 0-9, sender of Intent Response.
 */

class IntentResponse : public QObject {
    Q_OBJECT

public:
    IntentResponse();
    IntentResponse(QString status, QString action);
    IntentResponse(QString status, QString action,
                          int keyNumber);
    IntentResponse(const IntentResponse& other);
    ~IntentResponse();

    /**
     * @brief setIntentStatus, sets Intent Status.
     * @param intentStatus - Status of Intent to be set.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setIntentStatus(QString intentStatus);

    /**
     * @brief setIntentStatus, sets recent Apps Intent Action.
     * @param intentAction - Status of Intent to be set.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setIntentAction(QString intentAction);

    /**
     * @brief setExitAction, sets the Action which trigerred the exit of Intent.
     * @param exitAction - action which trigerred the exit of Intent.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setExitAction(QString exitAction);

    /**
     * @brief setExitActionDetails, sets Action Details which trigerred the exit of Intent.
     * @param exitKeyNumber - Value of the Key, in case action is triggered by Keys 0-9.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setExitActionDetails(int exitKeyNumber);

    /**
     * @brief setExitActionDetails, sets Action Details which trigerred the exit of Intent.
     * @param vcExitEventInfo - action info for VC event
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setExitActionDetails(QString vcExitEventInfo);

    /**
     * @brief getMatchingExitAction() Returns Matching Exit Action for the given App Exit Reason.
     * @param appExitReason - value of xapp Exit Reason.
     * @return Returns Matching Exit Action on Success & Empty String on failure.
     */
    QString getMatchingExitAction(const eAFM_ExitReason appExitReason);

    /**
     * @brief sendResponse, sends Intent Response.
     * @param Intent - Intent to which reponse is sent.
     * @param isIntentPassed - Flag indicates intent is passed or failed.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status sendResponse(Intent intent, bool isIntentPassed);

    /**
     * @brief clearResponse, clears Intent Response.
     * @return None
     */
    void clearResponse();

private:
    QString           m_status;             // Status of Intent
    QString           m_action;             // Action which triggered Intent Response
    int               m_keyNumber;          // Value of the Key, in case action is triggered by Keys 0-9
    QString           m_VCExitActionInfo;   // Exit action info for VC event
    QString           m_sender;             // Sender of Intent Response
    QString           m_intentAction;       // Intent Action Response
};

}

#endif /* __INTENTRESPONSE_H__ */