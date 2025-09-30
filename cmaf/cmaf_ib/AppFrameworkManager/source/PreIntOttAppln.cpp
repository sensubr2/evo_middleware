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


#include "PreIntOttAppln.h"
#include "AFMUtils.h"
#include "cmaflogger.h"
#include "AFMDBusServer.h"
#include "AFMRPCClient.h"
#include "PreIntOttAppConfig.h"
#ifdef FEATURE_ANALYTICS_LOGGER
#include "LaunchParameter.h"
#endif /* FEATURE_ANALYTICS_LOGGER */

/*
 *======================
 * PreIntOttAppln.cpp
 *======================
 * This class defines Pre-Integrated OTT Application which will be controlled by App Framework Mgr.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntOttApplnInfo, defines Pre-Integrated OTT Application Information.
 */

PreIntOttApplnInfo::PreIntOttApplnInfo ():
    m_suspendSupport(false)
{
    m_name = QString();
    m_version = QString();
    m_metaInfo = QString();

    qDebug() << "Initializing with default Constructor";
}


PreIntOttApplnInfo::PreIntOttApplnInfo (QString appName, bool suspendSupport)
{
    qDebug() << "Initializing with appName:" << appName << " suspendSupport:" << suspendSupport;

    m_name = appName;
    m_version = QString();
    m_metaInfo = QString();
    m_suspendSupport = suspendSupport;
}


PreIntOttApplnInfo::PreIntOttApplnInfo (QString appName, QString appVer, QString appMeta):
    m_suspendSupport(false)
{
    qDebug() << "Initializing with appName:" << appName << " appVer:" << appVer
             << " appMeta:" << appMeta;

    m_name = appName;
    m_version = appVer;
    m_metaInfo = appMeta;
}


PreIntOttApplnInfo::PreIntOttApplnInfo (QString appName, QString appVer, QString appMeta, bool suspendSupport)
{
    qDebug() << "Initializing with appName:" << appName << " appVer:" << appVer
             << " appMeta:" << appMeta << " suspendSupport:" << suspendSupport;

    m_name = appName;
    m_version = appVer;
    m_metaInfo = appMeta;
    m_suspendSupport = suspendSupport;
}


PreIntOttApplnInfo::PreIntOttApplnInfo (const PreIntOttApplnInfo& other):
      QObject(other.parent()),
      m_name(other.m_name),
      m_version(other.m_version),
      m_metaInfo(other.m_metaInfo),
      m_suspendSupport(other.m_suspendSupport)
{
}


PreIntOttApplnInfo& PreIntOttApplnInfo::operator= (const PreIntOttApplnInfo other)
{
    m_name = other.m_name;
    m_version = other.m_version;
    m_metaInfo = other.m_metaInfo;
    m_suspendSupport = other.m_suspendSupport;
    return *this;
}


PreIntOttApplnInfo::~PreIntOttApplnInfo ()
{
    qDebug() << "Calling with default Destructor";
}

/**
 * @brief PreIntOttAppln, defines Pre-Integrated OTT Application which will be controlled by App Framework Mgr.
 */

PreIntOttAppln::PreIntOttAppln ()
{
    m_name = QString();
    m_id = AFM_APP_ID_INVALID;
    m_state = AFM_APP_STATE_NOT_RUNNING;
    m_subType = AFM_APP_SUB_TYPE_PRIMARY;
    m_version = QString();

    m_launchParam = QString();
    m_location = QString();
    m_metaInfo = QString();
    m_xAppHelperInstance = NULL;
    m_pConfigInfo = NULL;

    qDebug() << "Initializing with default Constructor";
}


PreIntOttAppln::PreIntOttAppln (int appId, QString appName)
{
    qDebug() << "Initializing with appId:" << appId << " appName:" << appName;

    m_name = appName;
    m_id = appId;
    m_state = AFM_APP_STATE_NOT_RUNNING;
    m_subType = AFM_APP_SUB_TYPE_PRIMARY;
    m_version = QString();

    m_launchParam = QString();
    m_location = QString();
    m_metaInfo = QString();
    m_xAppHelperInstance = NULL;
    m_pConfigInfo = NULL;
}


PreIntOttAppln::~PreIntOttAppln ()
{
    qDebug() << "Terminating with default Destructor";
}


/**
 * @brief getDependentAppIdList() Gets List of Ids of dependent Apps for the Pre-Integrated OTT App.
 * @param None.
 * @return Valid Depdendent App Id List if available, else Empty List.
 */
QList<int> PreIntOttAppln::getDependentAppIdList()
{
    QList<int> dependentAppIdList = QList<int> ();

    if (NULL != m_pConfigInfo)
    {
        dependentAppIdList = m_pConfigInfo->getDependentAppIdList();
    }
    else
    {
        qWarning() << "Invalid App Configuration Instance for Pre-Integrated OTT App:" << m_name;
    }

    return dependentAppIdList;
}


/**
 * @brief initApp() initializes Pre-Integrated OTT App by loading App specific Config Data.
 * @param None
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntOttAppln::initApp()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API's

    qInfo() << "Init Pre-Integrated OTT App:" << m_name;

    /* Create Pre-Integrated OTT App Config Instance */
    m_pConfigInfo = new PreIntOttAppConfig();

    if (NULL == m_pConfigInfo)
    {
        qWarning() << "Failed to Create Configuration Instance for Pre-Integrated OTT App :" << m_name;
    }
    else
    {
        /* Load App specific Config Data*/
        status = m_pConfigInfo->loadData(m_name);

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Load Configuration for Pre-Integrated OTT App:" << m_name;
        }
        else
        {
            qInfo() << "Successfully Loaded Configuration for Pre-Integrated OTT App:" << m_name;

            /* Register XAppHelperInterface for the Pre-Integrated OTT App */
            status = registerAppInterface();
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to register AppInterface for Pre-Integrated OTT App:" << m_name;
            }
            else
            {
                qInfo() << "Successfully registered AppInterface for Pre-Integrated OTT App:" << m_name;
                retStatus = AFM_STATUS_SUCCESS;
            }
        }
    }

    return retStatus;
}


/**
 * @brief setAppState() Sets Application State of the Pre-Integrated OTT App.
 * @param appState - Application State to be set for the Pre-Integrated OTT App.
 * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntOttAppln::setAppState(eAFM_AppState appState)
{
    eAFM_Status     retStatus       = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status     apiStatus       = AFM_STATUS_FAILED;   //Return Status of this AFM RPC Client API
    AFMDBusServer*  pAFMDBusServer   = AFMDBusServer::getInstance();
    AFMRPCClient*   pAFMRPClient     = AFMRPCClient::getInstance();

    qTrace() << "appState:" << appState;

    /* Check if app State is Valid */
    if (true == isValidAppState(appState))
    {
        m_state = appState;
        if(NULL != pAFMDBusServer)
        {
            pAFMDBusServer->notifyPreIntOttAppStatus(m_name, m_state, m_launchParam);
        }
        else
        {
            qDebug() << "Failed to create AFMDBusServer Instance";
        }

        if(NULL != pAFMRPClient)
        {
            apiStatus = pAFMRPClient->setOTTAppState(m_name, m_state);
            if (AFM_STATUS_SUCCESS != apiStatus)
            {
                qWarning() << "Failed to notify RPC Client for App State:" << m_state
                           << " for App:" << m_name;
            }
        }
        else
        {
            qDebug() << "Failed to create pAFMRPClient Instance";
        }

        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qDebug() << "Invalid App State";
    }
    return retStatus;
}


/**
 * @brief resetApp() resets Pre-Integrated OTT App.
 * @param None.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntOttAppln::resetApp()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API's

    qTrace() << m_name << "App: Reset Requested";

    /* Check if xAppHelperInstance is valid */
    if (NULL != m_xAppHelperInstance)
    {
        /* Reset App State */
        status = m_xAppHelperInstance->resetApp(m_id);

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Reset App:" << m_name;
        }
        else
        {
            qInfo() << "Successfully sent request to Reset App:" << m_name;
            retStatus = AFM_STATUS_SUCCESS;
        }
    }
    else
    {
        qWarning() << "xAppHelperInstance is NULL";
    }

    return retStatus;
}

/**
 * @brief sendPayload() Send app payload (updated dial Launch Param) to Pre-Integrated OTT App
 * @param appPayloadType - App Payload type sent Pre-Integrated OTT App
 * @param appPayload - App Payload sent Pre-Integrated OTT App
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntOttAppln::sendPayload(eAFM_AppPayloadType appPayloadType, QString appPayload)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    qTrace() << "sendPayload for App with payloadData:" << appPayload
             << " and payloadType" << appPayloadType << " for App:" << m_name;
    do
    {
        /* Send only for Payload Type AFM_APP_PAYLOAD_TYPE_DIAL_LAUNCH_PARAM_UPDATE */
        if (AFM_APP_PAYLOAD_TYPE_DIAL_LAUNCH_PARAM_UPDATE != appPayloadType)
        {
            qWarning() << "Payload Type is not Update Launch Param :" << appPayloadType;
            break;
        }
        /* Check if Current Primary App is available to send payload */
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
                /* Update Pre-Integrated OTT App Launch Parameter */
                m_launchParam  = appPayload;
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
eAFM_Status PreIntOttAppln::systemResponse(QString reqType,
                QString respInfo, QString respStatus, QString errMessage)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    do
    {
        if (true == reqType.isEmpty() || true == respStatus.isEmpty())
        {
            qWarning() << "reqType or respStatus is Empty.";
            break;
        }

        /* Check if xAppHelperInstance is valid */
        if (NULL == m_xAppHelperInstance)
        {
            qWarning() << "xAppHelperInstance is NULL";
            break;
        }

        retStatus = m_xAppHelperInstance->systemResponse(m_name, reqType, respInfo, respStatus, errMessage);

        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to send systemResponse for App" << m_name;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        qInfo() << "Successfully sent systemResponse  for App" << m_name;

    } while(0);

   return retStatus;
}

#ifdef FEATURE_ANALYTICS_LOGGER
/**
 * @brief getAppIVPAInfo() Gets IVPA info of the Application.
 * @param None.
 * @return IVPA info of the Application.
 */
QJsonObject PreIntOttAppln::getAppIVPAInfo(void)
{
    return m_appIVPAObj;
}

/**
 * @brief setAppIVPAInfo() Sets IVPA info of the Application.
 * @param appIVPAObj - Application Info.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntOttAppln::setAppIVPAInfo(QJsonObject jsonObjIntentData)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  //Return Status of this API
    QJsonObject deepLink  = QJsonObject();

    do
    {
        if (!jsonObjIntentData.isEmpty())
        {
            if (jsonObjIntentData.contains(AFM_ANALYTICS_IVPA) && \
                jsonObjIntentData[AFM_ANALYTICS_IVPA].isObject())
            {
                // store IVPA object Data
                m_appIVPAObj = jsonObjIntentData.value(AFM_ANALYTICS_IVPA).toObject();
            }
            else
            {
                qWarning() << "Could not find IVPA Object field in IntentData Object";
                break;
            }

            bool formatLaunchArg = m_pConfigInfo->isFormatLaunchArgRequired();
            qInfo() << "formatLaunchArg "<<formatLaunchArg;

            // Store launchSource Info
            m_appIVPAObj.insert((AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER), \
            jsonObjIntentData[AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER].toString());

            if(jsonObjIntentData[AFM_LAUNCH_PARAM_DEEP_LINK_JSON_HEADER].isObject())
            {
                deepLink = jsonObjIntentData[AFM_LAUNCH_PARAM_DEEP_LINK_JSON_HEADER].toObject();

                if(deepLink.contains(AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER))
                {
                    QString value = deepLink[AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER].toString();
                    /* validate deepLinkUrl only for apps which needs formatting of launch arguments.
                       Netflix needs to be validated for valid URL, WPE does not need validation */
                    if (formatLaunchArg)
                    {
                        if (QUrl(value).isValid())
                        {
                            // update deeplinkURL
                            m_appIVPAObj.insert((AFM_ANALYTICS_DEEPLINK_URL), value);

                            // update launchSource as DEEPLINK only if launchSource is "promo"
                            if (0 == QString::compare(jsonObjIntentData[AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER].toString(),
                                AFM_LAUNCH_PARAM_LAUNCH_SOURCE_PROMO_JSON_VALUE, Qt::CaseSensitive))
                            {
                                m_appIVPAObj.insert((AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER), \
                                QString(AFM_ANALYTICS_DEEPLINK));
                            }
                        }
                        else
                        {
                            qWarning() << "deeplinkURL not sent due to invalid URL";
                        }
                    }
                    else
                    {
                        // update deeplinkURL
                        m_appIVPAObj.insert((AFM_ANALYTICS_DEEPLINK_URL), value);

                        // update launchSource as DEEPLINK only if launchSource is "promo"
                        if (0 == QString::compare(jsonObjIntentData[AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER].toString(),
                            AFM_LAUNCH_PARAM_LAUNCH_SOURCE_PROMO_JSON_VALUE, Qt::CaseSensitive))
                        {
                            m_appIVPAObj.insert((AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER), \
                            QString(AFM_ANALYTICS_DEEPLINK));
                        }
                    }
                }
            }
            retStatus = AFM_STATUS_SUCCESS;
        }
        else
        {
            m_appIVPAObj = QJsonObject();
            retStatus = AFM_STATUS_SUCCESS;
        }
    } while(0);

    return retStatus;
}
#endif /* FEATURE_ANALYTICS_LOGGER */

}
