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

#ifndef __PREINTOTTAPPLN_H__
#define __PREINTOTTAPPLN_H__

#include <QObject>
#include <QStringList>
#include "AFMDefs.h"
#include "PreIntApplication.h"

/*
 *====================
 * PreIntOttAppln.h
 *====================
 * This class defines Pre-Integrated OTT Application which will be controlled by App Framework Mgr.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntOttApplnInfo, defines Pre-Integrated OTT Application Information.
 */
class PreIntOttApplnInfo: public QObject {
Q_OBJECT

public:
    PreIntOttApplnInfo ();
    PreIntOttApplnInfo (QString appName, bool suspendSupport);
    PreIntOttApplnInfo (QString appName, QString appVer, QString appMeta);
    PreIntOttApplnInfo (QString appName, QString appVer, QString appMeta, bool suspendSupport);
    PreIntOttApplnInfo (const PreIntOttApplnInfo& other);
    PreIntOttApplnInfo& operator= (const PreIntOttApplnInfo other);
    ~ PreIntOttApplnInfo ();

public:
    QString                     m_name;     //Name of the Pre-Integrated OTT Application
    QString                     m_version;  //Version of the Pre-Integrated OTT Application
    QString                     m_metaInfo; //Metadata of the Pre-Integrated OTT Application ex:- ESN Data
    bool                        m_suspendSupport; //App Suspend Support Flag
};


/**
 * @brief PreIntOttAppln, defines Pre-Integrated OTT Application which will be controlled by App Framework Mgr.
 */
class PreIntOttAppln: public PreIntApplication {
Q_OBJECT
private:
    eAFM_ExitReason             m_exitReason; //Exit Reason, currently used only for killed state

public:
    PreIntOttAppln ();
    PreIntOttAppln (int appId, QString appName);
    ~ PreIntOttAppln ();

public:
    /**
     * @brief getDependentAppIdList() Gets List of Ids of dependent Apps.
     * @param None.
     * @return Valid Depdendent App Id List if available, else Empty List.
     */
    QList<int> getDependentAppIdList();


    /**
     * @brief initApp() initializes Pre-Integrated OTT App by loading App specific Config Data.
     * @param None
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initApp();


    /**
     * @brief setAppState() Sets Application State of the Pre-Integrated OTT App.
     * @param appState - Application State to be set for the Pre-Integrated OTT App.
     * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setAppState(eAFM_AppState appState);


    /**
     * @brief resetApp() resets Pre-Integrated OTT App.
     * @param None.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
     eAFM_Status resetApp();

     /**
     * @brief sendPayload() Send app payload (updated dial Launch Param) to Pre-Integrated OTT App
     * @param appPayloadType - App Payload type sent Pre-Integrated OTT App
     * @param appPayload - App Payload sent Pre-Integrated OTT App
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
     eAFM_Status sendPayload(eAFM_AppPayloadType appPayloadType, QString appPayload);

    /**
      * @brief systemResponse    system response for given request reqType.
      * @param reqType           request type
      * @param respInfo          response information
      * @param respStatus        respStatus: success/failure
      * @param  errMessage       error string on respStatus failure
      * @return SUCESS/FAILURE
      */
    eAFM_Status systemResponse(QString reqType, QString respInfo,
                                        QString respStatus, QString errMessage);

#ifdef FEATURE_ANALYTICS_LOGGER
    /**
     * @brief getAppIVPAInfo() Gets IVPA info of the Application.
     * @param None.
     * @return IVPA info of the Application.
     */
    QJsonObject getAppIVPAInfo(void);

    /**
     * @brief setAppIVPAInfo() Sets IVPA info of the Application.
     * @param launchSource - Application Info.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setAppIVPAInfo(QJsonObject appIVPAObj);
#endif /* FEATURE_ANALYTICS_LOGGER */

    /**
     * @brief getAppExitReason() Gets Exit reason of Application.
     *                           Currently used for killed state Only
     * @param None.
     * @return Exit Reason
     */
    inline eAFM_ExitReason getAppExitReason()
    {
        return m_exitReason;
    }

    /**
     * @brief setAppExitReason() Sets Application exit reason of the Application.
     *                           Currently used for killed state Only
     * @param exitReason - Application exit reason to be set for the Application.
     * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    inline eAFM_Status setAppExitReason(eAFM_ExitReason exitReason)
    {
        eAFM_Status status = AFM_STATUS_FAILED;
        if (exitReason > AFM_APP_EXIT_REASON_RESERVED && exitReason < AFM_APP_EXIT_REASON_MAX)
        {
            m_exitReason = exitReason;
            status  = AFM_STATUS_SUCCESS;
        }
        return status;
    }
};

}
#endif /* __PREINTOTTAPPLN_H__ */
