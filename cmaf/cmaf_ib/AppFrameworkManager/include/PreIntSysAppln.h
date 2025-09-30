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

#ifndef __PREINTSYSAPPLN_H__
#define __PREINTSYSAPPLN_H__

#include <QObject>
#include <QStringList>
#include "AFMDefs.h"
#include "PreIntApplication.h"

/*
 *====================
 * PreIntSysAppln.h
 *====================
 * This class defines Pre-Integrated System Application which will be controlled by App Framework Mgr.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntSysAppln, defines Pre-Integrated System Application which will be controlled by App Framework Mgr.
 */
class PreIntSysAppln: public PreIntApplication {
Q_OBJECT

public:
    PreIntSysAppln ();
    PreIntSysAppln (int appId, QString appName);
    ~ PreIntSysAppln ();

public:
    /**
     * @brief getDependentAppIdList() Gets List of Ids of dependent Apps for the Pre-Integrated System App.
     * @param None.
     * @return Empty List as it deosn't support Dependent Apps.
     */
    QList<int> getDependentAppIdList();


    /**
     * @brief initApp() initializes Pre-Integrated System App by loading App specific Config Data.
     * @param None
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initApp();


    /**
     * @brief setAppState() Sets Application State of the Pre-Integrated System App.
     * @param appState - Application State to be set for the Pre-Integrated System App.
     * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setAppState(eAFM_AppState appState);


    /**
     * @brief resetApp() resets Pre-Integrated System App.
     * @param None.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
     eAFM_Status resetApp();


    /**
     * @brief sendPayload() Send Payload to Pre-Integrated System App.
     * @param appPayloadType - Payload type like Dispaly MSG Time and MSG Timeout sent to Pre-Integrated System App.
     * @param appPayload - Payload of Pre-Integrated System App.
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
     * @return Empty QJsonObject as this is not applicable.
     */
    QJsonObject getAppIVPAInfo(void);

    /**
     * @brief setAppIVPAInfo() Sets IVPA info of the Application.
     * @param appIVPAObj - Empty Application Info as this is not applicable.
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
        return AFM_APP_EXIT_REASON_RESERVED;
    }

    /**
     * @brief setAppExitReason() Sets Application exit reason of the Application.
     *                           Currently used for killed state Only
     * @param exitReason - Application exit reason to be set for the Application.
     * @@return AFM_STATUS_FAILED always
     */
    inline eAFM_Status setAppExitReason(eAFM_ExitReason exitReason)
    {
        Q_UNUSED(exitReason);
        return AFM_STATUS_FAILED;
    }

};

}
#endif /* __PREINTSYSAPPLN_H__ */
