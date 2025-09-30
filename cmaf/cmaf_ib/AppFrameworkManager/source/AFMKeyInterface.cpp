/**
* Copyright (c) Synamedia Limited 2019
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
 *================
 *AFMKeyInterface
 *================
 *This provides interface that receives Keys required for Active Pre-Integrated OTT ]
 * Application and sends them to AFM App Task.
*/
#include <QDebug>
#include <stdio.h>
#include <stdlib.h>
#include "ipcutil.h"
#include "gfx_clientapi.h"
#include "gfx_clientapi_window.h"
#include "cmaflogger.h"
#include "AFMKeyInterface.h"

using namespace cmaf_appframeworkmgr;
/*
 **************************************************************************
 * List of Global Variables
 **************************************************************************
 */
AFMKeyInterface* AFMKeyInterface::m_psSingletonInstance     = NULL;
AFMOsUtils* AFMKeyInterface::m_psappOsUtilInstance          = NULL;
QList<uint32_t> AFMKeyInterface::m_activeAppKeyList         = QList<uint32_t>();

/*
 **************************************************************************
 * Function Prototype
 **************************************************************************
 */

/**
 * @brief gfxEventCallbackImpl() - Callback for graphics window event which recives keys form MW
 * @param event. has key code and key type
 * @return none.
 */
static void gfxEventCallbackImpl(GFX_WINDOW_EVENT *event);

/**
 * @brief notifyKeyEvent, notifies Keys received to AFM Task.
 * @param keyId - Application Key Identifier (HDI Key Code)
 * @param eAFM_KeyState - Key State - up, down or repeat.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
static void notifyKeyEvent (uint32_t keyId, eAFM_KeyState keyState);

/*
 **************************************************************************
 * Global Function Definitions
 **************************************************************************
 */

/**
 * @brief  AFMKeyInterface is the constructor for AFMKeyInterface
*/
AFMKeyInterface::AFMKeyInterface()
{
    qInfo() << "AFMKeyInterface :: AFMKeyInterface constructor ";

    m_psappOsUtilInstance = getOsUtilInstance();
    m_isInitialized = false;
    m_gfxClientId = IPCUTIL_INVALID_CLIENT_HANDLE;

    if (NULL == m_psappOsUtilInstance)
    {
        qWarning() << "Failed to Create OS Util Instance";
    }
}

/**
 * @brief  AFMKeyInterface is the constructor for AFMKeyInterface, initialized with appKeyList
 * @param  appKeyList qlist
*/
AFMKeyInterface::AFMKeyInterface(QList<uint32_t> appKeyList)
{
    m_psappOsUtilInstance   = getOsUtilInstance();
    m_isInitialized         = false;
    m_gfxClientId           = IPCUTIL_INVALID_CLIENT_HANDLE;

    qInfo() << "AFMKeyInterface :: AFMKeyInterface constructor with input Param Appkey List";

    if (NULL != m_psappOsUtilInstance)
    {
        if (false==appKeyList.isEmpty())
        {
            m_activeAppKeyList = appKeyList;
        }
        else
        {
            qWarning() << "AFMKeyInterface appKeyList is Empty";
        }
    }
    else
    {
        qWarning() << "Failed to Create OS Util Instance";
    }
}

/**
 * @brief  AFMKeyInterface is the destructor for AFMKeyInterface
 * @param  None.
 * @return None
 */
AFMKeyInterface::~AFMKeyInterface()
{
    qInfo() << "AFMKeyInterface :: ~AFMKeyInterface destructor ";

    if (m_activeAppKeyList.count())
    {
        m_activeAppKeyList.clear();
        qWarning() << "~AFMKeyInterface Active AppKeyList deleted";
    }
    destroyOsUtilInstance();
    m_psSingletonInstance = NULL;
}

/**
 * @brief  getOsUtilInstance Gets instance of AFMOsUtils
 * @param  None.
 * @return Returns AFMOsUtils object.
 */
AFMOsUtils* AFMKeyInterface::getOsUtilInstance(void)
{
    qInfo() << "Get Instance of AFMOsUtils ";

    if (m_psappOsUtilInstance == NULL)
    {
        qDebug() << "Create a new Instance of AFMOsUtils ";
        m_psappOsUtilInstance = new AFMOsUtils();

        if (NULL == m_psappOsUtilInstance)
        {
            qWarning() << "Failed to Create AFMOsUtils Instance";
        }
    }

    qDebug() << "Return Instance of AFMOsUtils ";
    return(m_psappOsUtilInstance);
}

/**
 * @brief  destroyOsUtilInst Destroys instance of AFMOsUtils
 * @param  None.
 * @return None
 */
void AFMKeyInterface::destroyOsUtilInstance(void)
{
    qDebug() << "Destroy Instance of AFMOsUtils ";

    if (NULL != m_psappOsUtilInstance)
    {
        delete m_psappOsUtilInstance;
        m_psappOsUtilInstance = NULL;
        qDebug() << "Delete m_psappOsUtilInstance";
    }
}

/**
 * @brief  getInstance gets Singleton instance of AFMKeyInterface
 * @param  None.
 * @return Returns AFMKeyInterface object.
 *         Returns Instance if already exists or creates new instance.
 */
AFMKeyInterface* AFMKeyInterface::getInstance(void)
{
    qInfo() << "getInstance without Param none ";

    if (NULL == m_psSingletonInstance)
    {
        qDebug() << "Creating new Instance of AFMKeyInterface ";
        m_psSingletonInstance = new AFMKeyInterface();

        if (NULL == m_psSingletonInstance)
        {
            qWarning() << "Failed to Create AFMKeyInterface Instance";
        }
    }

    qDebug() << "Return Instance of AFMKeyInterface ";
    return(m_psSingletonInstance);
}

/**
 * @brief  getInstance Gets Singleton instance of AFMKeyInterface
 * @param  appKeyList, which assign the current active appKeyList to AFM KeyClient
 * @return Returns AFMKeyInterface object.
 *         Returns Instance if already exists or creates new instance.
 */
AFMKeyInterface* AFMKeyInterface::getInstance(QList<uint32_t> appKeyList)
{
    qInfo() << "AFMKeyInterface :: getInstance with Param AppKey List ";

    do
    {
        /* Check appKeyList  is not Empty */
        if (true == appKeyList.isEmpty())
        {
            qWarning() << "AppKey List is empty";
            break;
        }
        /* Creating new Instance for AFMKeyInterface */
        if (NULL == m_psSingletonInstance)
        {
            qDebug() << "Creating new Instance of AFMKeyInterface ";
            m_psSingletonInstance = new AFMKeyInterface(appKeyList);

            if (NULL == m_psSingletonInstance)
            {
                qWarning() << "Failed to Create AFMKeyInterface Instance";
            }
        }
    }while(false);

    qDebug() << "Return Instance of AFMKeyInterface ";
    return(m_psSingletonInstance);
}

/**
 * @brief initGraphicsClient() - Initializes Client to receive Keys for the requested Pre-Integrated OTT Application.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMKeyInterface::initGraphicsClient(void)
{
    eAFM_Status             retStatus   = AFM_STATUS_SUCCESS;
    int32_t                 gfxStatus   = CLIENT_ERROR_OK;
    GraphicsClientParams    clientParams;
    GFXWindowCreateParam    gfxWindowCreateParam;

    qInfo() << "AFMKeyInterface :: initGraphicsClient";
    if (m_gfxClientId == IPCUTIL_INVALID_CLIENT_HANDLE)
    {
        /* populate invalid handle, so that new handle will be created by server */
        clientParams.handle        = IPCUTIL_INVALID_CLIENT_HANDLE;
        clientParams.pf_allocate   = malloc;
        clientParams.pf_free       = free;
        gfxStatus = GFX_createClient(&clientParams, &m_gfxClientId);
        if (CLIENT_ERROR_OK == gfxStatus)
        {
            gfxWindowCreateParam.plane_handle   = NULL;
            gfxWindowCreateParam.event_callback = gfxEventCallbackImpl;
            gfxStatus = GFX_createWindow(m_gfxClientId,&gfxWindowCreateParam);
            if (CLIENT_ERROR_OK == gfxStatus)
            {
                gfxStatus = GFX_HDOSDFlip(m_gfxClientId, true);
                if (CLIENT_ERROR_OK != gfxStatus)
                {
                    qWarning() << "GFX_HDOSDFlip Failed with status : " << gfxStatus << "m_gfxClientId : " << m_gfxClientId;
                }
            }
            else
            {
                qWarning() << "GFX_createWindow Failed with status : " << gfxStatus << "m_gfxClientId : " << m_gfxClientId;

                /* GFX_destroyClient will call IPCClient_Term which will terminate the IPCUtil_Init */
                gfxStatus = GFX_destroyClient(m_gfxClientId, GFX_CLOSURE_TYPE_SUSPEND_MODE);
                if (CLIENT_ERROR_OK != gfxStatus)
                {
                    qWarning() << "GFX_destroyClient Failed with status : " << gfxStatus << "m_gfxClientId : " << m_gfxClientId;
                }
                retStatus = AFM_STATUS_FAILED;
            }
        }
        else
        {
            qWarning() << "GFX_createClient Failed with status : " << gfxStatus << "m_gfxClientId : " << m_gfxClientId;
            retStatus = AFM_STATUS_FAILED;
        }
    }

    if (AFM_STATUS_SUCCESS != retStatus)
    {
        m_gfxClientId         = IPCUTIL_INVALID_CLIENT_HANDLE;
    }

    qDebug() << "initGraphicsClient return with status : " << retStatus;
    return retStatus;
}

/**
 * @brief setGraphicsClientVisibility() - Show or Hide the Pre-Integrated OTT Application and make client active.
 * @param visibility - TRUE to show Pre-Integrated OTT Application and FALSE to hide Pre-Integrated OTT Application
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMKeyInterface::setGraphicsClientVisibility(bool visibility)
{
    eAFM_Status    retStatus = AFM_STATUS_SUCCESS;
    int32_t        gfxStatus = CLIENT_ERROR_OK;

    qDebug() << "AFMKeyInterface :: setGraphicsClientVisibility called for client id : " << m_gfxClientId << "Visible : " <<visibility;

    if (m_gfxClientId != IPCUTIL_INVALID_CLIENT_HANDLE)
    {
        if(visibility)
        {
            gfxStatus = GFX_showWindow(m_gfxClientId);
            if (CLIENT_ERROR_OK != gfxStatus)
            {
                retStatus = AFM_STATUS_FAILED;
                qWarning() << " GFX_showWindow Failed with status : " << gfxStatus << "m_gfxClientId : " << m_gfxClientId;
            }
        }
        else
        {
            gfxStatus = GFX_hideWindow(m_gfxClientId);
            if (CLIENT_ERROR_OK != gfxStatus)
            {
                retStatus = AFM_STATUS_FAILED;
                qWarning() << " GFX_hideWindow Failed with status : " << gfxStatus << "m_gfxClientId : " << m_gfxClientId;
            }
        }
    }
    else
    {
        retStatus = AFM_STATUS_FAILED;
        qWarning() << "setGraphicsClientVisibility Invalid Client id : " << m_gfxClientId;
    }

    qDebug() << "setGraphicsClientVisibility return with status : " << retStatus;
    return retStatus;
}

/**
 * @brief termGraphicsClient() - Destroy  window and keyclient of active Pre-Integrated OTT Application.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMKeyInterface::termGraphicsClient(void)
{
    eAFM_Status     retStatus = AFM_STATUS_FAILED;
    int32_t         gfxStatus = CLIENT_ERROR_OK;

    qDebug() << "AFMKeyInterface :: termGraphicsClient";

    if (m_gfxClientId != IPCUTIL_INVALID_CLIENT_HANDLE)
    {
        gfxStatus = GFX_HDOSDFlip(m_gfxClientId, false);
        if (CLIENT_ERROR_OK != gfxStatus)
        {
            qWarning() << "GFX_HDOSDFlip Failed with status : " << gfxStatus << "m_gfxClientId : " << m_gfxClientId;
        }
        gfxStatus = GFX_destroyWindow(m_gfxClientId);
        if (CLIENT_ERROR_OK == gfxStatus)
        {
            /* GFX_destroyClient will call IPCClient_Term which will terminate the IPCUtil_Init */
            gfxStatus = GFX_destroyClient(m_gfxClientId, GFX_CLOSURE_TYPE_SUSPEND_MODE);
            if (CLIENT_ERROR_OK == gfxStatus)
            {
                m_gfxClientId   = IPCUTIL_INVALID_CLIENT_HANDLE;
                retStatus       = AFM_STATUS_SUCCESS;
            }
            else
            {
                qWarning() << "GFX_destroyClient Failed with status : " << gfxStatus << "m_gfxClientId : " << m_gfxClientId;
                retStatus = AFM_STATUS_FAILED;
            }
        }
        else
        {
            retStatus = AFM_STATUS_FAILED;
            qWarning() << "GFX_destroyClient Failed with status : " << gfxStatus << "m_gfxClientId" << m_gfxClientId;
        }
    }

    qDebug() << "termGraphicsClient return with status : " << retStatus;
    return retStatus;
}

/**
 * @brief initKeyClient() - Initializes Client to receive Keys for the requested Pre-Integrated OTT Application.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMKeyInterface::initKeyClient ()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;

    qInfo() << "AFMKeyInterface :: initKeyClient : "<< m_isInitialized;
    if(!m_isInitialized)
    {
        retStatus = initGraphicsClient();
        if (AFM_STATUS_SUCCESS == retStatus)
        {
            m_isInitialized = true;
            qWarning() << "Sucess to Init Key Client Interface !!";
        }
        else
        {
            m_gfxClientId = false;
            qWarning() << "Failed to Init Key Client Interface !!";
        }
    }

    qDebug() << "initKeyClient return with status : " << retStatus;
    return retStatus;
}

/**
 * @brief startKeyClient() - starts receiving Keys for the requested Pre-Integrated OTT Application.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMKeyInterface::startKeyClient ()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;

    qDebug() << "AFMKeyInterface :: startKeyClient : " << m_isInitialized;
    if(m_isInitialized)
    {
        retStatus = setGraphicsClientVisibility(true);
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to START Key Client Interface !!";
        }
    }

    qDebug() << "startKeyClient return with status : " << retStatus;
    return retStatus;
}

/**
 * @brief stopKeyClient() - stops receiving Keys for the requested Pre-Integrated OTT Application.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMKeyInterface::stopKeyClient ()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;

    qDebug() << "AFMKeyInterface :: stopKeyClient : " << m_isInitialized;
    if(m_isInitialized)
    {
        retStatus = setGraphicsClientVisibility(false);
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to STOP Key Client Interface !!";
        }
    }

    qDebug() << "stopKeyClient return with status : " << retStatus;
    return retStatus;
}

/**
 * @brief termKeyClient() - Destroy Client which receives Keys for the requested Pre-Integrated OTT Application.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMKeyInterface::termKeyClient ()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;

    qDebug() << "AFMKeyInterface :: termKeyClient : " << m_isInitialized;
    if(m_isInitialized)
    {
        retStatus = termGraphicsClient();
        if (AFM_STATUS_SUCCESS == retStatus)
        {
            qWarning() << "Sucessfully TERMINATED Key Client Interface !!";
            m_isInitialized = false;
            m_gfxClientId = IPCUTIL_INVALID_CLIENT_HANDLE;
        }
        else
        {
            qWarning() << "Failed to TERMINATE Key Client Interface !!";
        }
    }

    qDebug() << "termKeyClient return with status : " << retStatus;
    return retStatus;
}

/*
 **************************************************************************
 * Internal Function Definition
 **************************************************************************
 */

/**
 * @brief gfxEventCallbackImpl() - Callback for graphics window event which recives keys form MW
 * @param event. has key code and key type
 * @return none.
 */
static void gfxEventCallbackImpl(GFX_WINDOW_EVENT *event)
{
    eAFM_KeyState       keyState                = AFM_KEY_INVALID;

    if (NULL == event)
    {
        qWarning() << "gfxEventCallbackImpl event is NULL or afmKey is not Initialized";
    }
    else
    {
        /* TODO Front Pannel Key testing is not possible bcos there is not FP Key in current box */
        if((event->type == GFX_EVENT_IR_KEY) || (event->type == GFX_EVENT_FP_KEY))
        {
            switch(event->e.key.type)
            {
                case GFX_KEY_EVENT_PRESS:
                keyState = AFM_KEY_DOWN;
                break;

                case GFX_KEY_EVENT_RELEASE:
                keyState = AFM_KEY_UP;
                break;

                default:
                keyState = AFM_KEY_INVALID;
                break;
            }
        }
        if (keyState != AFM_KEY_INVALID)
        {
            notifyKeyEvent (event->e.key.key_code, keyState);
            qDebug() << "notifyKeyEvent key_type : " << event->e.key.type << "Key_code : " <<event->e.key.key_code;
        }
        else
        {
            qWarning() << "gfxEventCallbackImpl :: INVALID KEY STATE ";
        }
    }
}

/**
 * @brief notifyKeyEvent, notifies Keys received to AFM App Task.
 * @param keyId - Application Key Identifier (HDI Key Code)
 * @param eAFM_KeyState - Key State - up, down or repeat.
 * @return Returns None.
 */
static void notifyKeyEvent (uint32_t keyId, eAFM_KeyState keyState)
{
    eAFM_Status         notifyStatus            = AFM_STATUS_FAILED;
    AFMKeyInterface*    pafmKeyInterfaceInst    = AFMKeyInterface::getInstance();
    AFMOsUtils*         pafmOsUtilInstance      = NULL;
    bool                isInitialized           = false;
    mqd_t               msgQueue                = -1;
    QList<uint32_t>     activeAppKeyList;

    if(NULL != pafmKeyInterfaceInst)
    {
       pafmOsUtilInstance   = pafmKeyInterfaceInst->getOsUtilInstance();
       activeAppKeyList     = pafmKeyInterfaceInst->getActiveAppKeyList();
       isInitialized        = pafmKeyInterfaceInst->getAFMInitialized();
    }
    if( (NULL != pafmOsUtilInstance) && (isInitialized) )
    {
        msgQueue = pafmOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
        if (-1 != msgQueue)
        {
            /* Verify input Key and send to apps */
            if ((!activeAppKeyList.empty()) && (-1 != activeAppKeyList.indexOf(keyId)))
            {
                tAFM_EventInfo afmEeventInfo;
                uint32_t eventSize;
                /* TODO Front Pannel Keys need to handle */
                afmEeventInfo.m_eventId                                 = AFM_EVENT_HANDLE_RCU_KEY;
                afmEeventInfo.m_eventPayload.m_keyEventData.m_keyId     = keyId;
                /* Mapping GFX_KEY_EVENT_PRESS(AFM_KEY_DOWN) & GFX_KEY_EVENT_RELEASE (AFM_KEY_UP) validate AFMKeyClient.cpp */
                afmEeventInfo.m_eventPayload.m_keyEventData.m_keyState  = keyState;
                eventSize                                               = sizeof(afmEeventInfo);
                qInfo () << "keyState : " << keyState << "keyId : " << keyId;

                notifyStatus = pafmOsUtilInstance->msgQueueSend (msgQueue,
                                                &afmEeventInfo,
                                                eventSize,
                                                AFM_MSGQ_PRIO_HIGH);
                if (AFM_STATUS_SUCCESS != notifyStatus)
                {
                    qWarning() << "Unable to send msg to queue";
                }
            }
            else
            {
                qWarning() << "Unable to find "<< keyId << " in registered keylist";
            }
            /* After Key post close the msg queue */
            notifyStatus = pafmOsUtilInstance->msgQueueClose(&msgQueue);
            if (AFM_STATUS_SUCCESS != notifyStatus)
            {
                qDebug() << "msgQueueClose failed";
            }
        }
        else
        {
            qWarning() << "Invalid msg queue";
        }
    }
    else
    {
        qWarning() << "OS Util Instance in Unavailable";
    }
}

/* AFMKeyInterface.cpp */
