/**
* Copyright (c) Synamedia Limited 2020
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
* AppResetInterface header
*==================
 * AppResetInterface file is an AFM interface to reset all apps data.
 * This includes all function protoype related to AppResetInterface.
 * It also responsible for resetting all the  Pre-Integrated OTT Apps.
 * The reset reqest is intiated by MW Process using the AppEngine RPC Client
 * Acknowledge the reset status via AppEngine RPC Client
 */

#ifndef APPRESETINTERFACE_H
#define APPRESETINTERFACE_H
#include "AFMOsUtils.h"

using namespace cmaf_appframeworkmgr;
/*
**************************************************************************
* List of Defines and Qstring const Variables
**************************************************************************
*/

class AppResetInterface : public QObject
{
    Q_OBJECT
private:
    static AppResetInterface*       m_psAppResetInstance;       // Singleton Instance of the AppResetInterface Implemention
    static AFMOsUtils*              m_psOsUtilInstance;         // Instance of OS Utils
    bool                            m_isInitialized;            // Variable holding AppResetInterface Initialization status

    /**
     * @brief AppResetInterface() - constructor for AppResetInterface.
     */
    AppResetInterface();

public:

    /**
     * @brief AppResetInterface() - destructor for AppResetInterface.
     */
    ~AppResetInterface ();

    /**
     * @brief init - Initializes App Reset Interface to reset all Pre Int OTT APPs data.
     * @param  None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status init();

    /**
     * @brief term() - Terminate App Reset Interface.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status term(void);

    /**
     * @brief  getInstance gets Singleton instance of AppResetInterface
     * @param  None.
     * @return Returns AppResetInterface object.
     *         Returns Instance if already exists or creates new instance.
     */
    static AppResetInterface* getInstance();

    /**
     * @brief  getOsUtilInstanceance Gets instance of AFMOsUtils
     * @param  None.
     * @return Returns AFMOsUtils object.
     */
    static AFMOsUtils* getOsUtilInstance(void);

    /**
     * @brief  destroyOsUtilInstance Destroys instance of AFMOsUtils
     * @param  None.
     * @return None
     */
    void destroyOsUtilInstance(void);

    /**
     * @brief  resetOttAppsCallback - Callback fuction which request OTT APPs Reset.
     * @param  None.
     * @return  None.
     */
    void resetOttAppsCallback(void);

    /**
     * @brief  notifyOttAppsResetStatus - Notify OTT Apps Reset status to AppEngine RPC Client.
     * @param  None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status notifyOttAppsResetStatus(void);
};

#endif // APPRESETINTERFACE_H