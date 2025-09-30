/**
 *  Copyright (c) Synamedia Limited 2022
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
 *==============
 * AFMVCDBusClient.cpp
 *==============
 * @brief This File contains code for Application Framework Manager to register with Voice controller(VC) as a client.
 *        Methods provided  by Voice controller module shall be invoked from here
 *        Events notified by Voice controller modules to be handled here
 */
#include "AFMConfiguration.h"
#include "AFMConfigDefs.h"
#include "AFMVCDefs.h"
#include "AFMVCDBusClient.h"
#include "cmaflogger.h"
#include "AFMUtils.h"

static const QString vcDbusPath = "/synamedia/voice/control";
static const QString vcDbusName = "synamedia.voice.control";

using namespace cmaf_appframeworkmgr;

/*
 **************************************************************************
 * List of Global Variables
 **************************************************************************
 */
AFMVCDBusClient* AFMVCDBusClient::m_psVCDbusClientInstance = NULL;
AFMOsUtils* AFMVCDBusClient::m_psOsUtilInstance = NULL;

/*
 **************************************************************************
 * Function Definitions
 **************************************************************************
 */

/**
 * @brief  AFMVCDBusClient is the constructor for AFMVCDBusClient
 * @param QObject *parent object of Parent classes
 * @return None.
 */
AFMVCDBusClient::AFMVCDBusClient(QObject *parent) : QObject(parent)
{
    qInfo() << "AFMVCDBusClient :: AFMVCDBusClient constructor ";
    m_isInitialized         = false;
    m_isSignalConnected     = false;
    m_pVCInterface           = NULL;
}

/**
 * @brief  formCommandString forms the fixed part of the command string
 * @param  command - command string
 * @param  version - command version num
 * @param  clientName - Name of the client who send the command
 * @param  cmdObj -  command json object
 * @param  cmdParamObj - command params json object
 * @return None.
 */
void AFMVCDBusClient::formCommandString(QString command, int version, QMap <QString,QString> paramsList,
                                               QJsonObject &cmdObj, QJsonObject& cmdParamObj)
{
    cmdObj.insert(AFM_VC_VERSION_STRING, version);
    cmdObj.insert(AFM_VC_COMMAND_STRING, command);

    foreach ( const auto& paramKey, paramsList.keys() )
    {
        const auto& paramValue = paramsList[ paramKey ];
        cmdParamObj.insert(paramKey, paramValue);
        qDebug() << "paramKey" << paramKey;
        qDebug() << "paramValue" << paramValue;
        qDebug() << "paramObj" << cmdParamObj;
    }

    cmdObj.insert(AFM_VC_PARAMS_STRING, cmdParamObj);

}

/**
 * @brief  sendCommand sends the formatted command to VC server
 * @param  cmdObj -  command json object
 * @param  response - response string provided by SERVER API
 * @return eAFM_Status - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMVCDBusClient::sendCommand(QJsonObject& cmdObj, QString& response)
{
    QJsonDocument input(cmdObj);
    QString vcCommand = input.toJson(QJsonDocument::Indented);
    eAFM_Status retStatus = AFM_STATUS_FAILED;
    int status = AFM_VC_FAIL;

    if (m_pVCInterface != NULL)
    {
        qDebug() << "vcCommand" << vcCommand;
        status = m_pVCInterface->sendVcCmd(vcCommand, response);

        if (status == AFM_VC_SUCCESS)
        {
            qInfo()<<"AFMVCDBusClient::sendCommand : response" << response;
            retStatus = AFM_STATUS_SUCCESS;
        }
        else
        {
            qWarning()<<"ERR:AFMVCDBusClient::sendCommand - Request sent to VC DBUS server failed => ";
        }
    }
    else
    {
        qWarning()<<"ERR:AFMVCDBusClient::AFMVCDBudClient not instantiated, cannot send command to VC";
    }

    return retStatus;
}
/**
 * @brief  setAppFocusToVC informs the VC about the change in focus
 * @param  appName - Name application for which the focus is changed
 * @param  focus   - IndicatedWhether the APP got focus or lost focus
 * @return eAFM_Status - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMVCDBusClient::setAppFocusToVC(QString appName, bool focus)
{
    QJsonObject appStateCmdObj = QJsonObject();
    QJsonObject appStateParamObj = QJsonObject();
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;
    QMap <QString,QString> paramsList = QMap <QString,QString>();
    QString response = QString();

    paramsList.insert(AFM_VC_CLIENTNAME_STRING, AFM_VC_CLIENT_NAME);

    /**** Append params specific to app state command ****/
    if (focus == true)
    {
        paramsList.insert(AFM_VC_STATE_STRING, AFM_VC_PREINIT_OTT_APP_IN_FOCUS);
    }
    else
    {
        paramsList.insert(AFM_VC_STATE_STRING, AFM_VC_PREINIT_OTT_APP_OUT_OF_FOCUS);
    }

    paramsList.insert(AFM_VC_APPNAME_STRING, appName);

    /**** Create the command ****/
    formCommandString(AFM_VC_CMD_APPSTATE,
                        AFM_VC_CMD_VERSION,
                        paramsList,
                        appStateCmdObj,
                        appStateParamObj);

    /**** send app state command to VC server ****/
    retStatus = sendCommand(appStateCmdObj, response);

    return retStatus;
}

/**
 * @brief  registerVCAFMClient registers AFM as VC DBUS client
 * @param  None.
 * @return eAFM_Status - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMVCDBusClient:: registerVCAFMClient(void)
{
    QJsonObject registerCmdObj = QJsonObject();
    QJsonObject registerParamObj = QJsonObject();
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;
    QString response = QString();
    QMap <QString,QString> paramsList;

    paramsList.insert(AFM_VC_CLIENTNAME_STRING, AFM_VC_CLIENT_NAME);

    /**** Create the command ****/
    formCommandString(AFM_VC_CMD_REGISTER, AFM_VC_CMD_VERSION,
                      paramsList, registerCmdObj,
                      registerParamObj);

    /**** send register command to VC server ****/
    retStatus = sendCommand(registerCmdObj, response);

    return retStatus;
}

/**
 * @brief  deRegisterVCAFMClient deregisters AFM DBUS client from VC
 * @param  None.
 * @return eAFM_Status - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMVCDBusClient:: deRegisterVCAFMClient(void)
{
    QJsonObject deRegisterCmdObj = QJsonObject();
    QJsonObject deRegisterParamObj = QJsonObject();
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;
    QString response = QString();
    QMap <QString,QString> paramsList;

    paramsList.insert(AFM_VC_CLIENTNAME_STRING, AFM_VC_CLIENT_NAME);

    /**** Create the command ****/
    formCommandString(AFM_VC_CMD_DEREGISTER, AFM_VC_CMD_VERSION,
                      paramsList, deRegisterCmdObj,
                      deRegisterParamObj);

    /**** send deregister command to VC server ****/
    retStatus = sendCommand(deRegisterCmdObj, response);

    return retStatus;
}

/**
 * @brief  handleVCNotificationData matches the input vc data
           with the config and finds the corresponding target action
 * @param  vcNotificationData data in json format sent by VC
 * @return None
 */
void AFMVCDBusClient::handleVCNotificationData(QJsonObject vcNotificationData)
{
    QJsonDocument doc(vcNotificationData);
    QString vcNotificationDataString(doc.toJson(QJsonDocument::Compact));
    tAFM_EventInfo VCEventInfo = {(eAFM_Event)0};;
    char *VCEventDataPtr = VCEventInfo.m_eventPayload.m_VCNotificationInfo.m_VCData;
    eAFM_Status status = AFM_STATUS_FAILED;
    mqd_t msgQueue = -1;
    int vcDataLen = 0;

    qDebug() << "AFMVCDBusClient::handleVCNotificationData: " <<  vcNotificationDataString;

    VCEventInfo.m_eventId = AFM_EVENT_HANDLE_VC_NOTIFICATION;

    if (vcNotificationDataString.isEmpty() == false)
    {
        vcDataLen = strlen(vcNotificationDataString.toUtf8().constData());

        strncpy(VCEventDataPtr, vcNotificationDataString.toUtf8().constData(), vcDataLen);
        VCEventDataPtr[vcDataLen] = 0;

        if (m_psOsUtilInstance != NULL)
        {
            msgQueue = m_psOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);

            if (-1 != msgQueue)
            {
                status = m_psOsUtilInstance->msgQueueSend(msgQueue,
                                                           &VCEventInfo,
                                                           sizeof(VCEventInfo),
                                                           AFM_MSGQ_PRIO_HIGH);
                /**** Failed to send VC event to AFM task ****/

                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Unable to send msg to queue";
                }

                /**** AFMVCDBusClient VC Notification: Close the msg queue ****/

                status = m_psOsUtilInstance->msgQueueClose(&msgQueue);
                if (AFM_STATUS_SUCCESS != status)
                {
                    qDebug() << "msgQueueClose failed";
                }
            }
        }
        else
        {
            qWarning() << "OSUtils instance not available, Could not notify VC event to AFM task";
        }
    }
    else
    {
        qWarning() << "Invalid notification from VC";
    }
}

/**
 * @brief  vcNotifySlot - Events notified from Voice controller server handled here
 * @param  Notification string.
 * @return None
 */
void AFMVCDBusClient::vcNotifySlot(const QString& vcNotification)
{
    QJsonParseError err;
    QJsonDocument vcNotifyJsonDoc = QJsonDocument::fromJson(vcNotification.toLatin1(), &err);
    QJsonObject vcNotifyJsonObj = QJsonObject();

    if (vcNotifyJsonDoc.isNull())
    {
        qWarning() << "AFMVCDBusClient:vcNotifySlot(): Failed to create JSON obj bcoz jsonDoc is Null";
    }
    else if (vcNotifyJsonDoc.isEmpty())
    {
        qWarning() << "AFMVCDBusClient:vcNotifySlot(): Failed to create Json obj bcoz jsonDoc is Empty ";
    }
    else if (vcNotifyJsonDoc.isObject() == false)
    {
        qWarning() << "AFMVCDBusClient:vcNotifySlot(): Failed to create Json obj bcoz jsonDoc is not an object ";
    }
    else
    {
        vcNotifyJsonObj = vcNotifyJsonDoc.object();

        if(vcNotifyJsonObj.isEmpty())
        {
            qWarning() << "AFMVCDBusClient:vcNotifySlot: json_obj.isEmpty";
        }
        else
        {
            handleVCNotificationData(vcNotifyJsonObj);
        }
    }
    qDebug() << "AFMVCDBusClient::vcNotifySlot Json object: " << vcNotifyJsonDoc.object();
}

/**
 * @brief  getOsUtilInstanceance Gets instance of AFMOsUtils
 * @param  None.
 * @return Returns AFMOsUtils object.
 */
AFMOsUtils* AFMVCDBusClient::getOsUtilInstance(void)
{
    qInfo() << "AFMDBusServer::getOsUtilInstance()Get Instance of AFMOsUtils ";

    if (m_psOsUtilInstance == NULL)
    {
        qDebug() << "Create a new Instance of AFMOsUtils ";
        m_psOsUtilInstance = new AFMOsUtils();

        if (NULL == m_psOsUtilInstance)
        {
            qWarning() << "Failed to Create AFMOsUtils Instance";
        }
    }

    qDebug() << "Return Instance of AFMOsUtils ";
    return(m_psOsUtilInstance);
}

/**
 * @brief init - Initializes Application Framework Manager DBus Client handling
                 for Voice controller DBUS server
 * @param  vcConfigInfo Json array containing VC configuration
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMVCDBusClient::init(QJsonArray vcConfigInfoJsonArray)
{
    eAFM_Status             retStatus   = AFM_STATUS_FAILED;
    qInfo() << "AFMVCDBusClient::init()" ;

    do
    {
        if(m_isInitialized)
        {
            qWarning() << " AFMVCDBusClient::init() is already initialized";
            retStatus = AFM_STATUS_SUCCESS;
            break;
        }

        /**** Cache the VC config info ****/
        if (vcConfigInfoJsonArray.isEmpty() == true)
        {
            qWarning() << "Valid VC config not found";
            break;
        }

        m_vcConfigInfoJsonArray = vcConfigInfoJsonArray;

        /***** Create instance of voice controller DBUS interface ****/
        m_pVCInterface = new SynamediaVoiceControlInterface(vcDbusName, vcDbusPath,
                                                            QDBusConnection::sessionBus(), this);
        if (m_pVCInterface == NULL)
        {
            qWarning() << "ERR: AFMVCDBusClient::init() Failed to Create SynamediaVoiceControlInterface Instance";
            break;
        }

        if (false == m_pVCInterface->isValid())
        {
            qWarning() << "ERR: AFMVCDBusClient::init() Remote VC DBUS server interface is not created yet";
            break;
        }

        qInfo() << "AFMVCDBusClient::init() All set, Registering for VC signal";

        /**** Connect alexa voice control notification function  ****/
        m_isSignalConnected = connect(m_pVCInterface, SIGNAL(AFM_notify(const QString& )),
                                     this, SLOT(vcNotifySlot(const QString&)));

        AFMOsUtils* psOsUtilInstance = getOsUtilInstance();

        if (NULL == psOsUtilInstance)
        {
            qDebug() << "ERR: AFMDBusServer::init() Failed to Create AFMOsUtils Instance";
            break;
        }

        /***** Register AFM as a client to VC server ****/
        retStatus = registerVCAFMClient();

        if (AFM_STATUS_SUCCESS == retStatus)
        {
            qInfo() << "AFMVCDBusClient::init() successfully registered DBUS";
            m_isInitialized = true;
        }
        else
        {
            qWarning() << "ERR:AFMVCDBusClient::init() Failed to register AFM as a client to VC server";
        }
    }while(false);

    if (retStatus != AFM_STATUS_SUCCESS)
    {
        if(m_pVCInterface)
        {
            if (true == m_isSignalConnected)
            {
               bool isDisconnected = disconnect(m_pVCInterface, SIGNAL(AFM_notify(const QString& )),
                                                   this, SLOT(vcNotifySlot(const QString&)));
                 if (isDisconnected == false)
                 {
                     qWarning() << "ERR:AFMVCDBusClient::init() Failed to disconnect AFM_Notify signal";
                 }
                 else
                 {
                     m_isSignalConnected = false;
                 }
            }
            if (m_psOsUtilInstance != NULL)
            {
                destroyOsUtilInstance();
            }
            delete m_pVCInterface;
        }
    }
    return retStatus;
}

/**
 * @brief  getInstance gets Singleton instance of AFMVCDBusClient
 * @param  None.
 * @return Returns AFMVCDBusClient object.
 *         Returns Instance if already exists or creates new instance.
 */
AFMVCDBusClient* AFMVCDBusClient::getInstance(void)
{
    qInfo() << "AFMVCDBusClient::getInstance() without Param none ";

    if (NULL == m_psVCDbusClientInstance)
    {
        m_psVCDbusClientInstance = new AFMVCDBusClient();

        if (NULL == m_psVCDbusClientInstance)
        {
            qWarning() << "AFMVCDBusClient:getInstance,ERR:Failed to Create AFMVCDBusClient Instance";
        }
    }
    return(m_psVCDbusClientInstance);
}


/**
 * @brief  destroyOsUtilInstance Destroys instance of AFMOsUtils
 * @param  None.
 * @return None
 */
void AFMVCDBusClient::destroyOsUtilInstance(void)
{
    qDebug() << "AFMVCDBusClient :: destroyOsUtilInstance Destroy Instance of AFMOsUtils ";

    if (NULL != m_psOsUtilInstance)
    {
        delete m_psOsUtilInstance;
        m_psOsUtilInstance = NULL;
        qDebug() << "Delete m_psOsUtilInstance";
    }
}

/**
 * @brief term - Terminate the Application Framework Manager DBus client communication
                 with voice controller for Pre-Integrated OTT Application.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMVCDBusClient::term(void)
{
    eAFM_Status     retStatus   = AFM_STATUS_SUCCESS;
    qInfo() << "AFMVCDBusClient::term: " << m_isInitialized;

    if(m_isInitialized)
    {
        if (NULL != m_psOsUtilInstance)
        {
            delete m_psOsUtilInstance;
            m_psOsUtilInstance = NULL;
            qDebug() << "Delete m_psOsUtilInstance";
        }

        retStatus = deRegisterVCAFMClient();

        m_isInitialized = false;
    }

    if(m_pVCInterface)
    {
        if (true == m_isSignalConnected)
        {
            bool isDisconnected = disconnect(m_pVCInterface, SIGNAL(AFM_notify(const QString& )),
                                               this, SLOT(vcNotifySlot(const QString&)));
            if (isDisconnected == false)
            {
                qWarning() << "ERR:AFMVCDBusClient::init() Failed to disconnect AFM_Notify signal";
            }
            else
            {
                m_isSignalConnected = false;
            }
        }
        delete m_pVCInterface;
        m_pVCInterface = NULL;
    }
    return retStatus;
}

/**
 * @brief  ~AFMVCDBusClient is the destructor for AFMVCDBusClient
 * @param  None.
 * @return None
 */
AFMVCDBusClient::~AFMVCDBusClient(void)
{
    qInfo() << "AFMVCDBusClient :: ~AFMVCDBusClient destructor ";

    m_pVCInterface = NULL;
    m_psVCDbusClientInstance  = NULL;
    m_isInitialized           = false;
    m_isSignalConnected       = false;
    m_psOsUtilInstance        = NULL;
}

/* AFMVCDBusClient.cpp */
