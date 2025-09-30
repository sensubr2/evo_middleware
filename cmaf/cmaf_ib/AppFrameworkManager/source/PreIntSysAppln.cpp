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


#include "PreIntSysAppln.h"
#include "AFMUtils.h"
#include "cmaflogger.h"
#include "PreIntSysAppConfig.h"

/*
 *======================
 * PreIntSysAppln.cpp
 *======================
 * This class defines Pre-Integrated System Application which will be controlled by App Framework Mgr.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntSysAppln, defines Pre-Integrated System Application which will be controlled by App Framework Mgr.
 */

PreIntSysAppln::PreIntSysAppln ()
{
    m_name = QString();
    m_id = AFM_APP_ID_INVALID;
    m_state = AFM_APP_STATE_NOT_RUNNING;
    m_subType = AFM_APP_SUB_TYPE_DEPENDENT;
    m_version = QString();

    m_launchParam = QString();
    m_location = QString();
    m_metaInfo = QString();
    m_xAppHelperInstance = NULL;
    m_pConfigInfo = NULL;

    qDebug() << "Initializing with default Constructor";
}


PreIntSysAppln::PreIntSysAppln (int appId, QString appName)
{
    qDebug() << "Initializing with appId:" << appId << " appName:" << appName;

    m_name = appName;
    m_id = appId;
    m_state = AFM_APP_STATE_NOT_RUNNING;
    m_subType = AFM_APP_SUB_TYPE_DEPENDENT;
    m_version = QString();

    m_launchParam = QString();
    m_location = QString();
    m_metaInfo = QString();
    m_xAppHelperInstance = NULL;
    m_pConfigInfo = NULL;
}


PreIntSysAppln::~PreIntSysAppln ()
{
    qDebug() << "Terminating with default Destructor";
}


/**
 * @brief getDependentAppIdList() Gets List of Ids of dependent Apps for the Pre-Integrated System App.
 * @param None.
 * @return Empty List as it deosn't support Dependent Apps.
 */
QList<int> PreIntSysAppln::getDependentAppIdList()
{
    return QList<int>();
}


/**
 * @brief initApp() initializes Pre-Integrated System App by loading App specific Config Data.
 * @param None
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntSysAppln::initApp()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API's

    qInfo() << "Init Pre-Integrated System App:" << m_name;

    /* Create Pre-Integrated System App Config Instance */
    m_pConfigInfo = new PreIntSysAppConfig();

    if (NULL == m_pConfigInfo)
    {
        qWarning() << "Failed to Create Configuration Instance for Pre-Integrated Sys App :" << m_name;
    }
    else
    {
        /* Load App specific Config Data*/
        status = m_pConfigInfo->loadData(m_name);

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Load Configuration for Pre-Integrated App:" << m_name;
        }
        else
        {
            qInfo() << "Successfully Loaded Configuration for Pre-Integrated App:" << m_name;

            /* Register XAppHelperInterface for the Pre-Integrated Sys App */
            status = registerAppInterface();
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to register AppInterface for Pre-Integrated Sys App:" << m_name;
            }
            else
            {
                qInfo() << "Successfully registered AppInterface for Pre-Integrated Sys App:" << m_name;
                retStatus = AFM_STATUS_SUCCESS;
            }
        }
    }

    return retStatus;
}


/**
 * @brief setAppState() Sets Application State of the Pre-Integrated System App.
 * @param appState - Application State to be set for the Pre-Integrated System App.
 * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntSysAppln::setAppState(eAFM_AppState appState)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    qTrace() << "appState:" << appState;

    /* Check if app State is Valid */
    if (true == isValidAppState(appState))
    {
        m_state = appState;
        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qDebug() << "Invalid App State";
    }
    return retStatus;
}


/**
 * @brief resetApp() resets Pre-Integrated System App.
 * @param None.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntSysAppln::resetApp()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    qTrace() << m_name << "App: Reset Request Not Supported";

    /* Currently there is no requirement to support App Reset for Pre-Integrated System App */
    return retStatus;
}

/**
 * @brief sendPayload() Send Payload to Pre-Integrated System App.
 * @param appPayloadType - Payload type like Dispaly MSG Time and MSG Timeout sent to Pre-Integrated System App.
 * @param appPayload - Payload of Pre-Integrated System App.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntSysAppln::sendPayload(eAFM_AppPayloadType appPayloadType, QString appPayload)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    qInfo() << " Send Payload data: " << appPayload
            << " with Payload type: " << appPayloadType
            << " for App: " << m_name;
    do
    {
        /* Send only for Payload Type related to Display Message/Param */
        if (AFM_APP_PAYLOAD_TYPE_DISPLAY_MSG != appPayloadType &&
            AFM_APP_PAYLOAD_TYPE_DISPLAY_MSG_TIMEOUT != appPayloadType &&
            AFM_APP_PAYLOAD_TYPE_REMOVE_MSG != appPayloadType &&
            AFM_APP_PAYLOAD_TYPE_REMOVE_ALL_MSG != appPayloadType )
        {
            qWarning() << "Payload Type is not Display Param :" << appPayloadType;
            break;
        }
        if (true == appPayload.isEmpty())
        {
            qWarning() << "Payload Data is Empty.";
            break;
        }
        /* Check if xAppHelperInstance is valid */
        if (NULL != m_xAppHelperInstance)
        {
            /* Send update payload data */
            retStatus = m_xAppHelperInstance->sendPayload(m_id, appPayloadType, appPayload);

            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Failed to Send App payload  for App" << m_name;
                retStatus = AFM_STATUS_FAILED;
            }
            else
            {
                qInfo() << "Successfully sent App payload  for App" << m_name;
            }
        }
        else
        {
            qWarning() << "xAppHelperInstance is NULL";
        }
    } while(0);
    return retStatus;
}

/**
* @brief systemResponse    system response for given request reqType.
* @param reqType                  request type
* @param respInfo                 response information
* @param respStatus                error status: success/failure
* @param  errMessage              error string on respStatus failure
* @return SUCESS/FAILURE
*/
eAFM_Status PreIntSysAppln::systemResponse(QString reqType,
                QString respInfo, QString respStatus, QString errMessage)
{
    qTrace() << "Not Supported!!! SystemResponse for reqType:" << reqType << " respInfo:"
             << respInfo << " respStatus:" << respStatus << " errMessage:" << errMessage;

    /* There is no requirement to support systemResponse for Pre-Integrated System App */
    return AFM_STATUS_FAILED;
}

#ifdef FEATURE_ANALYTICS_LOGGER
/**
 * @brief getAppIVPAInfo() Gets IVPA info of the Application.
 * @param None.
 * @return Empty QJsonObject as this is not applicable.
 */
QJsonObject PreIntSysAppln::getAppIVPAInfo(void)
{
    QJsonObject appIVPAObj; // Constructs an empty object

    return appIVPAObj;
}

/**
 * @brief setAppIVPAInfo() Sets IVPA info of the Application.
 * @param appIVPAObj - Empty Application Info as this is not applicable.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntSysAppln::setAppIVPAInfo(QJsonObject appIVPAObj)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    qTrace() << "Not Supported!!! Set IVPAInfo: " << appIVPAObj;

    // This Method always fail, as this is not applicable.
    return retStatus;
}

#endif /* FEATURE_ANALYTICS_LOGGER */

}
