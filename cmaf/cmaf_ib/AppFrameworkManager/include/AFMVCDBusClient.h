/**
* Copyright (c) Synamedia Limited 2022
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
*==================
* AFMVCDBusClient header
*==================
* @brief This Class defines for AFMDBus Client interfaces which will invoke the APIs provided by Voice controller DBUS server .
*        Also it defines the Handler to be implemented for the notifications provided by VC DBUS server
*/


#ifndef AFMVCDBUSCLIENT_H
#define AFMVCDBUSCLIENT_H

#include <QObject>
#include "AFMDefs.h"
#include "vc_interface.h"
#include "AFMOsUtils.h"

using namespace cmaf_appframeworkmgr;

/*
**************************************************************************
* List of Defines and Qstring const Variables
**************************************************************************
*/

class AFMVCDBusClient : public QObject
{
    Q_OBJECT
private:
    static AFMVCDBusClient*           m_psVCDbusClientInstance;     // Singleton Instance of the AFMVCDBusClient Implemention
    static AFMOsUtils*                m_psOsUtilInstance;           // Instance of OS Utils
    bool                              m_isInitialized;              // Variable holding AFMVCDBusClient Initialization status
    SynamediaVoiceControlInterface*   m_pVCInterface;               // Instance of Voice Controller DBUS interface
    bool                              m_isSignalConnected;          // status of signal connect to the voice controller singal

    /**
     * @brief m_vcConfigInfoJsonArray - Contains Voice controller related Configuration Details.
     */
    QJsonArray m_vcConfigInfoJsonArray;

    AFMVCDBusClient(QObject *parent=0);             // @brief AFMVCDBusClient is the constructor for AFMVCDBusClient

    /**
     * @brief  registerVCAFMClient registers AFM as VC DBUS client
     * @param  None.
     * @return eAFM_Status - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status registerVCAFMClient(void);

    /**
     * @brief  deRegisterVCAFMClient deregisters AFM DBUS client from VC
     * @param  None.
     * @return eAFM_Status - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status deRegisterVCAFMClient(void);

    /**
     * @brief  sendCommand sends the formatted command to VC Server
     * @param  cmdObj -  command json object
     *         response - response provided from server API
     * @return eAFM_Status - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status sendCommand(QJsonObject& cmdObj, QString& response);


    /**
     * @brief  formCommandString forms the fixed part of the command string
     * @param  command - command string
     * @param  version - command version num
     * @param  clientName - Name of the client who send the command
     * @param  cmdObj -  command json object
     * @param  cmdParamObj - command params json object
     * @return None.
     */
        void formCommandString(QString command, int version, QMap <QString,QString> paramsList,
                                                       QJsonObject &cmdObj, QJsonObject& cmdParamObj);

    /**
     * @brief  handleVCNotificationData matches the input vc data
               with the config and finds the corresponding target action
     * @param  vcNotificationData data in json format sent by VC
     * @return None
     */
    void handleVCNotificationData(QJsonObject vcNotificationData);

public:
  /**
    * @brief  getInstance gets Singleton instance of AFMVCDBusClient
    * @param  None.
    * @return Returns AFMVCDBusClient object.
    *         Returns Instance if already exists or creates new instance.
    */
    static AFMVCDBusClient* getInstance(void);

    /**
     * @brief  init - Initializes Application Framework Manager DBus Client handling for Voice controller DBUS server
     * @param  vcConfigInfo Json Array of Voice controller related configurations
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status init(QJsonArray vcConfigInfoJsonArray);

    /**
     * @brief term - Terminate the Application Framework Manager DBus client communication
                     with voice controller for Pre-Integrated OTT Application.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status term(void);

    /**
     * @brief  setAppFocusToVC informs the VC about the change in focus
     * @param  appName - Name application for which the focus is changed
     *         focus   - Whether the APP got focus or lost focus
     * @return eAFM_Status - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setAppFocusToVC(QString appName, bool focus);

    /**
     * @brief  getOsUtilInstanceance Gets instance of AFMOsUtils
     * @param  None.
     * @return Returns AFMOsUtils object.
     */
    AFMOsUtils* getOsUtilInstance(void);

    /**
     * @brief  destroyOsUtilInstance Destroys instance of AFMOsUtils
     * @param  None.
     * @return None
     */
    void destroyOsUtilInstance(void);

    /**
    * @brief  ~AFMVCDBusClient is the destructor for AFMVCDBusClient
    */
    ~AFMVCDBusClient ();


public Q_SLOTS: // METHODS

    /**
     * @brief  vcNotifySlot - Events notified from Voice controller server handled here
     *                        Notified signal is SIGNAL(AFM_notify(const QString& )
     * @param  Notification string.
     * @return None
     */
    void vcNotifySlot(const QString& vcNotification);
};

#endif // AFMVCDBUSCLIENT_H
