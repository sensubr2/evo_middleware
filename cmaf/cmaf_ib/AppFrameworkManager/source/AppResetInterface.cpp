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

/**
 *================
 * AppResetInterface.cpp
 *================
 * AppResetInterface file is an AFM interface to reset all apps data.
 * This includes Initialization and Termination of AppResetInterface.
 * It also responsible for resetting all the  Pre-Integrated OTT Apps.
 * The reset reqest is intiated by MW Process using the AppEngine RPC Client
 * Acknowledge the reset status via AppEngine RPC Client
 */

#include "AppResetInterface.h"
#include "cmaflogger.h"
#include "AFMRPCClient.h"

using namespace cmaf_appframeworkmgr;

/*
 **************************************************************************
 * List of Global Variables
 **************************************************************************
 */
AppResetInterface* AppResetInterface::m_psAppResetInstance = NULL;
AFMOsUtils* AppResetInterface::m_psOsUtilInstance = NULL;

/*
 **************************************************************************
 * Function Definitions
 **************************************************************************
 */

/**
 * @brief AppResetInterface() - constructor for AppResetInterface.
 */
AppResetInterface::AppResetInterface()
{
    qDebug() << "AppResetInterface::AppResetInterface constructor";
    m_isInitialized = false;
}

/**
 * @brief AppResetInterface() - destructor for AppResetInterface.
 */
AppResetInterface::~AppResetInterface ()
{
    qDebug() << "AppResetInterface::AppResetInterface destructor";
    m_psAppResetInstance = NULL;
    m_isInitialized = false;
}


/**
 * @brief init - Initializes App Reset Interface to reset all Pre Int OTT APPs data.
 * @param  None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AppResetInterface::init()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;
    AFMRPCClient* pAfmRPCClientInstance = AFMRPCClient::getInstance();

    do
    {
        if (m_isInitialized)
        {
            qWarning() << "AppResetInterface::init() is already initialized";
            retStatus = AFM_STATUS_SUCCESS;
            break;
        }
        m_psOsUtilInstance = getOsUtilInstance();
        if (NULL == m_psOsUtilInstance)
        {
            qWarning() << "Failed to Create AFMOsUtils Instance";
            break;
        }
        if (NULL != pAfmRPCClientInstance)
        {
            retStatus = pAfmRPCClientInstance->registerOttAppsResetCallback();
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Failed to Register OTT Apps Reset OTT Apps Callback";
            }
        }
        else
        {
            qWarning() << "Failed to Create AFMRPCClient Instance";
        }
        m_isInitialized = true;
    }while (false);

    return retStatus;
}


/**
 * @brief term() - Terminate App Reset Interface.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AppResetInterface::term()
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;
    AFMRPCClient* pAfmRPCClientInstance = AFMRPCClient::getInstance();

    if (m_isInitialized)
    {
        if (NULL != m_psOsUtilInstance)
        {
            delete m_psOsUtilInstance;
            m_psOsUtilInstance = NULL;
            qInfo() << "Delete m_psappOsUtilInstance";
        }
        if (NULL != pAfmRPCClientInstance)
        {
            retStatus = pAfmRPCClientInstance->deRegisterOttAppsResetCallback();
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Failed to De-Register OTT Apps Reset Callback";
            }
        }
        pAfmRPCClientInstance = NULL;
        m_isInitialized = false;
    }

    return retStatus;
}


/**
 * @brief  getInstance gets Singleton instance of AppResetInterface
 * @param  None.
 * @return Returns AppResetInterface object.
 *         Returns Instance if already exists or creates new instance.
 */
AppResetInterface* AppResetInterface::getInstance(void)
{
    if (NULL == m_psAppResetInstance)
    {
        qInfo() << "Creating new Instance of AppResetInterface";
        m_psAppResetInstance = new AppResetInterface();

        if (NULL == m_psAppResetInstance)
        {
            qWarning() << "Failed to Create AppResetInterface Instance";
        }
    }
    qDebug() << "Return Instance of AppResetInterface";

    return(m_psAppResetInstance);
}


/**
 * @brief  getOsUtilInstanceance Gets instance of AFMOsUtils
 * @param  None.
 * @return Returns AFMOsUtils object.
 */
AFMOsUtils* AppResetInterface::getOsUtilInstance(void)
{
    if (NULL == m_psOsUtilInstance)
    {
        qInfo() << "Create a new Instance of AFMOsUtils";
        m_psOsUtilInstance = new AFMOsUtils();

        if (NULL == m_psOsUtilInstance)
        {
            qWarning() << "Failed to Create AFMOsUtils Instance";
        }
    }

    qDebug() << "Return Instance of AFMOsUtils";

    return(m_psOsUtilInstance);
}


/**
 * @brief  destroyOsUtilInstance Destroys instance of AFMOsUtils
 * @param  None.
 * @return None
 */
void AppResetInterface::destroyOsUtilInstance(void)
{
    if (NULL != m_psOsUtilInstance)
    {
        delete m_psOsUtilInstance;
        m_psOsUtilInstance = NULL;
        qDebug() << "Delete m_psappOsUtilInstance";
    }
}


/**
 * @brief  resetOttAppsCallback - Callback fuction which request OTT APPs Reset.
 * @param  None.
 * @return  None.
 */
void AppResetInterface::resetOttAppsCallback(void)
{
    eAFM_Status status = AFM_STATUS_FAILED;
    mqd_t msgQueue = -1;
    tAFM_EventInfo appsResetEventInfo;

    do
    {
        if (!m_isInitialized)
        {
            qWarning() << "AppResetInterface is not initailized";
            break;
        }
        //Future Use to support AFM_APP_RESET_MODE_PARTIALLY
        appsResetEventInfo.m_eventId = AFM_EVENT_RESET_APPS;
        appsResetEventInfo.m_eventPayload.m_appResetEventInfo.m_appResetMode = AFM_APP_RESET_MODE_FULL;

        msgQueue = m_psOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
        if (-1 != msgQueue)
        {
            status = m_psOsUtilInstance->msgQueueSend(msgQueue,
                                                        &appsResetEventInfo,
                                                        sizeof(appsResetEventInfo),
                                                        AFM_MSGQ_PRIO_HIGH);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Unable to send msg to queue";
            }
            status = m_psOsUtilInstance->msgQueueClose(&msgQueue);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "msgQueueClose failed";
            }
        }
    } while(0);
}

/**
 * @brief  notifyOttAppsResetStatus - Notify OTT Apps Reset status to AppEngine RPC Client.
 * @param  None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AppResetInterface::notifyOttAppsResetStatus(void)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    AFMRPCClient* pAfmRPCClientInstance = AFMRPCClient::getInstance();

    if (pAfmRPCClientInstance != NULL)
    {
        retStatus = pAfmRPCClientInstance->notifyOttAppsResetStatusAck();
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to notify OttAppsReset Status";
        }
    }
    else
    {
        qWarning() << "Failed to Create AFMRPCClient Instance";
    }

    return retStatus;
}

/* AppResetInterface.cpp */
