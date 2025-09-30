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


#ifndef __AFMKEYINTERFACE_H__
#define __AFMKEYINTERFACE_H__

/*
 *===================
 * AFMKeyInterface.h
 *===================
 * This provides interface that receives Keys required for Current Pre-Integrated OTT Application and sends them to AFM Task.
 */

#include <QObject>
#include "AFMDefs.h"
#include "AFMOsUtils.h"

using namespace cmaf_appframeworkmgr;

namespace cmaf_appframeworkmgr
{
/**
 * @brief AFMKeyInterface, provides interface that receives Keys required for Current Pre-Integrated OTT Application and sends them to AFM Task.
 */

class AFMKeyInterface : public QObject {
    Q_OBJECT

private:
     static AFMKeyInterface      *m_psSingletonInstance; // Singleton Instance of the AFM Key Interface
     static AFMOsUtils           *m_psappOsUtilInstance; // Instance of OS Utils
     static QList<uint32_t>       m_activeAppKeyList;    // Variable holding Active App Key List
     int32_t                      m_gfxClientId;         // Variable holding GFX(GRAPHICS) clientId for AFMkey client
     bool                         m_isInitialized;       // Variable holding AFMkey client Initialization status

    /* @brief AFMKeyInterface is the constructor for AFMKeyInterface */
    AFMKeyInterface ();

  /**
    * @brief  AFMKeyInterface is the constructor for AFMKeyInterface, initialized with appKeyList
    * @param  appKeyList qlist
    */
    AFMKeyInterface(QList<uint32_t> appKeyList);

  /**
    * @brief  destroyOsUtilInstance Destroys instance of AFMOsUtils
    * @param  None.
    * @return None
    */
    void destroyOsUtilInstance(void);
  /**
    * @brief initGraphicsClient() - Initializes Client to receive Keys for the requested Pre-Integrated OTT Application.
    * @param None.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status initGraphicsClient(void);

  /**
    * @brief setGraphicsClientVisibility() - Show or Hide the Pre-Integrated OTT Application and make client active.
    * @param visibility - TRUE to show Pre-Integrated OTT Application and FALSE to hide Pre-Integrated OTT Application
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status setGraphicsClientVisibility(bool visibility);

  /**
    * @brief termGraphicsClient() - Destroy  window and keyclient of active Pre-Integrated OTT Application.
    * @param None.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status termGraphicsClient(void);

public:
  /**
    * @brief  getOsUtilInstance Gets instance of AFMOsUtils
    * @param  None.
    * @return Returns AFMOsUtils object.
    */
    static AFMOsUtils* getOsUtilInstance(void);

  /**
    * @brief  getActiveAppKeyList , gets the current active appKeyList which set by initAFMKeyInterface
    * @param  None
    * @return On Success returns current active AppKeyList
    */
    static QList<uint32_t> getActiveAppKeyList(void) { return m_activeAppKeyList; }

  /**
    * @brief  getInstance gets Singleton instance of AFMKeyInterface
    * @param  None.
    * @return Returns AFMKeyInterface object.
    *         Returns Instance if already exists or creates new instance.
    */
    static AFMKeyInterface* getInstance(void);

  /**
    * @brief  getInstance Gets Singleton instance of getInstance
    * @param  appKeyList, provides the current active appKeyList
    * @return Returns AFMKeyInterface object.
    *         Returns Instance if already exists or creates new instance.
    */
    static AFMKeyInterface* getInstance(QList<uint32_t> appKeyList);

  /**
    * @brief getGFXInitialized() - returns AFMInit status
    * @param None
    * @return - TRUE if AFM Key Client is already Initialized.
    */
   bool getAFMInitialized() { return m_isInitialized; }

  /**
    * @brief  AFMKeyInterface is the destructor for AFMKeyInterface
    */
    ~AFMKeyInterface ();

  /**
    * @brief initKeyClient() - Initializes Client to receive Keys for the requested Pre-Integrated OTT Application.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status initKeyClient ();

  /**
    * @brief termKeyClient() - destroys Client which receives Keys for the requested Pre-Integrated OTT Application.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status termKeyClient ();

  /**
    * @brief startKeyClient() - starts receiving Keys for the requested Pre-Integrated OTT Application.
    * @param None.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status startKeyClient ();

  /**
    * @brief stopKeyClient() - stops receivings Keys for the requested Pre-Integrated OTT Application.
    * @param None.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status stopKeyClient ();

};

}
#endif /* __AFMKEYINTERFACE_H__ */
