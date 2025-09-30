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

/*
 *===================
 * AFMRPCClient.h
 *===================
 * This Class is responsible for providing AppEngine RPC Client Interface. This includes Initialization
 * and Termination of AppEngine RPC Client. It also sends Diagnostics Information of the Pre-Integrated
 * OTT Application to Middleware Process using the AppEngine Client.
 */

#include <QDebug>
#include "cmaflogger.h"
#include "AFMRPCClient.h"
#include "SettingsAndSystemStatusUtils.h"

#ifdef __cplusplus
extern "C" {
#endif

/* General includes */
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "ipcutil.h"

#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apiipc.h"
#include "apidlddg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "transportstream.h"
#include "diagnostics.h"
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "preintottapp.h"
#include "pinman.h"
#include "safe_lib.h"
#ifdef __cplusplus
}
#endif
#include "AppResetInterface.h"


using namespace cmaf_appframeworkmgr;


/*
 **************************************************************************
 * List of Macros
 **************************************************************************
 */

/**
 * @brief RPC_APP_LAUNCH_DENIAL_REASON_ID_MAP, defines Mapper for App Launch Denial Reason Value.
 */
#define RPC_APP_LAUNCH_DENIAL_REASON_ID_MAP                                                                 \
  {                                                                                                         \
    {OTTAPP_DENIAL_REASON_NONE,                                         AFM_APP_LAUNCH_DENIAL_REASON_NONE}, \
    {OTTAPP_DENIAL_REASON_UNKNOWN,                                      AFM_APP_LAUNCH_DENIAL_REASON_UNKNOWN}, \
    {OTTAPP_DENIAL_REASON_UNAUTHORIZED,                                 AFM_APP_LAUNCH_DENIAL_REASON_UNAUTHORIZED}, \
    {OTTAPP_DENIAL_REASON_NON_COMPATIBLE,                               AFM_APP_LAUNCH_DENIAL_REASON_NON_COMPATIBLE}, \
    {OTTAPP_DENIAL_REASON_PROV_NOT_READY,                               AFM_APP_LAUNCH_DENIAL_REASON_PROV_NOT_READY}, \
    {OTTAPP_DENIAL_REASON_CA_MSG_INSERT_CARD,                           AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_INSERT_CARD}, \
    {OTTAPP_DENIAL_REASON_CA_MSG_CARD_INVALID,                          AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_CARD_INVALID}, \
    {OTTAPP_DENIAL_REASON_CA_MSG_CARD_NOT_AUTHORISED,                   AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_CARD_NOT_AUTHORISED}, \
    {OTTAPP_DENIAL_REASON_CA_MSG_SECURITY_PROBLEM,                      AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_SECURITY_PROBLEM}, \
    {OTTAPP_DENIAL_REASON_CA_MSG_WRONG_VIEWING_CARD,                    AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_WRONG_VIEWING_CARD}, \
    {OTTAPP_DENIAL_REASON_CA_MSG_USE_NEW_CARD,                          AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_USE_NEW_CARD}, \
    {OTTAPP_DENIAL_REASON_CA_MSG_SPECIAL,                               AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_SPECIAL}, \
    {OTTAPP_DENIAL_REASON_CA_MSG_WRONG_CARD_TYPE,                       AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_WRONG_CARD_TYPE}, \
    {OTTAPP_DENIAL_REASON_COMMERCIAL_STB,                               AFM_APP_LAUNCH_DENIAL_REASON_COMMERCIAL_STB}, \
    {OTTAPP_DENIAL_REASON_PARTIAL_DISCONNECT,                           AFM_APP_LAUNCH_DENIAL_REASON_PARTIAL_DISCONNECT}, \
    {OTTAPP_DENIAL_REASON_APP_NOT_AVAILABLE,                            AFM_APP_LAUNCH_DENIAL_REASON_APP_NOT_AVAILABLE}, \
    {OTTAPP_DENIAL_REASON_SOFTWARE_UPDATE_REQUIRED,                     AFM_APP_LAUNCH_DENIAL_REASON_SOFTWARE_UPDATE_REQUIRED}, \
    {OTTAPP_DENIAL_REASON_APP_NOT_AVAILABLE_SOFTWARE_UPDATE_REQUIRED,   AFM_APP_LAUNCH_DENIAL_REASON_APP_NOT_AVAILABLE_SOFTWARE_UPDATE_REQUIRED}, \
    {OTTAPP_DENIAL_REASON_SYSTEM_TIME_NOT_VALID,                        AFM_APP_LAUNCH_DENIAL_REASON_SYSTEM_TIME_NOT_VALID}, \
    {OTTAPP_DENIAL_REASON_CA_MSG_CARD_BLACKEDOUT,                       AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_CARD_BLACKEDOUT}, \
    {OTTAPP_DENIAL_REASON_PROV_UPDATE_NOT_READY,                        AFM_APP_LAUNCH_DENIAL_REASON_PROV_UPDATE_NOT_READY}, \
    {OTTAPP_DENIAL_REASON_PROV_IN_PROGRESS,                             AFM_APP_LAUNCH_DENIAL_REASON_PROV_IN_PROGRESS}, \
    {OTTAPP_DENIAL_REASON_PROV_UPDATE_IN_PROGRESS,                      AFM_APP_LAUNCH_DENIAL_REASON_PROV_UPDATE_IN_PROGRESS}, \
    {OTTAPP_DENIAL_REASON_PROV_ABOUT_TO_START,                          AFM_APP_LAUNCH_DENIAL_REASON_PROV_ABOUT_TO_START}, \
    {OTTAPP_DENIAL_REASON_PROV_UPDATE_ABOUT_TO_START,                   AFM_APP_LAUNCH_DENIAL_REASON_PROV_UPDATE_ABOUT_TO_START} \
  };


/**
 * @brief RPC_APP_STATE_MAP, defines Mapper for App State.
 */
#define RPC_APP_STATE_MAP                                                               \
  {                                                                                     \
    {AFM_APP_STATE_NOT_RUNNING,         PREINTOTTAPPS_APP_STATE_KILLED},                \
    {AFM_APP_STATE_LAUNCH_IN_PROGRESS,  PREINTOTTAPPS_APP_STATE_ACTIVE_IN_PROGRESS},    \
    {AFM_APP_STATE_RUNNING,             PREINTOTTAPPS_APP_STATE_ACTIVE},                \
    {AFM_APP_STATE_SUSPEND_IN_PROGESS,  PREINTOTTAPPS_APP_STATE_SUSPEND_IN_PROGESS},    \
    {AFM_APP_STATE_SUSPENDED,           PREINTOTTAPPS_APP_STATE_SUSPENDED},             \
    {AFM_APP_STATE_KILL_IN_PROGRESS,    PREINTOTTAPPS_APP_STATE_KILL_IN_PROGRESS}       \
  };


/*
 **************************************************************************
 * List of Global Variables
 **************************************************************************
 */
AFMRPCClient* AFMRPCClient::m_pAFMRPCClientInstance = NULL;

namespace cmaf_appframeworkmgr
{


/**
 * @brief AFMRPCClient, this Class is responsible for providing AppEngine RPC Client Interface.
 * This includes Initialization and Termination of AppEngine RPC Client. It also sends Diagnostics
 * Information of the Pre-Integrated OTT Application to Middleware Process using the AppEngine Client.
 */


/**
 * @brief AFMRPCClient() - constructor for AFMRPCClient.
 */
AFMRPCClient::AFMRPCClient ():
    m_isInitialized(false)
{
    qDebug() << "Initializing with default Constructor";
}


/**
 * @brief ~AFMRPCClient() - destructor for AFMRPCClient
 */
AFMRPCClient::~AFMRPCClient ()
{
    qDebug() << "Destructor Triggered";
    m_pAFMRPCClientInstance = NULL;
}


/**
 * @brief  getInstance() - returns Singleton Instance of AFMRPCClient.
 * @param  None.
 * @return Returns AFMRPCClient Instance on Success and NULL on Failure.
 */
AFMRPCClient* AFMRPCClient::getInstance(void)
{
    /* Check if Singleton Instance of AFMRPCClient is already available.
     * If not, create a new Singleton Instance for the AFMRPCClient */
    if (m_pAFMRPCClientInstance == NULL)
    {
        qDebug() << "Creating new Singleton Instance";

        m_pAFMRPCClientInstance = new AFMRPCClient();

        if (NULL == m_pAFMRPCClientInstance)
        {
            qWarning() << "Failed to Create Singleton Instance";
        }
    }
    else
    {
        qDebug() << "Return Existing Singleton Instance";
    }

    return(m_pAFMRPCClientInstance);
}


/**
 * @brief init() - Initializes Application Framework Manager RPC Client.
 * @param  None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMRPCClient::init()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    /* Initialize AFM RPC Client */
    retStatus = initAppEngineRPCClient();

    if (AFM_STATUS_SUCCESS == retStatus)
    {
        qInfo() << "Successfully Initialized AFM RPC Client.";
    }
    else
    {
        qWarning() << "Failed to Initialize AFM RPC Client. Status :" << retStatus;
    }

    return retStatus;
}


/**
 * @brief term() - Destroys Application Framework Manager RPC Client.
 * @param  None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMRPCClient::term()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    /* Terminate AFM RPC Client */
    retStatus = termAppEngineRPCClient();

    if (AFM_STATUS_SUCCESS == retStatus)
    {
        qInfo() << "Successfully Terminated AFM RPC Client.";
    }
    else
    {
        qWarning() << "Failed to Terminate AFM RPC Client. Status: " << retStatus;
    }

    return retStatus;
}


/**
 * @brief setOttAppCount() - Sets OTT App Count required for App Diagnostics using RPC Client.
 * @param appCount - OTT Application Count.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMRPCClient::setOttAppCount(uint8_t appCount)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS status = ERROR; //Return Status of AppEngine Client API's

    /* Validate App Count */
    if (appCount > EPGE_MAX_PRE_INT_OTT_APPLICATION)
    {
        qWarning() << "InValid OTT App Count:" << appCount;
    }
    else
    {
        /* Set PreIntegrated OTT App Count via AppEngine RPC Client */
        status = ENGAPIDiagnosticsSetPreIntOTTAppCount((UBYTE)appCount);

        if (OK == status)
        {
            qInfo() << "Successfully Set OTT App Count via AppEngine RPC Client.";
            retStatus = AFM_STATUS_SUCCESS;
        }
        else
        {
            qWarning() << "Failed to Set OTT App Count via AppEngine RPC Client. Status: " << status;
        }
    }

    return retStatus;
}


/**
 * @brief enableBootupSettingsNotification() - Inform middleware to initiate the settings notification
 * @param None
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMRPCClient:: enableBootupSettingsNotification(void)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS status = ERROR;

    status = ENGAPIPREINTOTTAPPEnableSettingsNotification();

    if (OK == status)
    {
        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qWarning() << "Failed to enable the settings notification" << status;
    }

    return retStatus;
}


/**
 * @brief setOttAppDiagInfo() - Sets OTT App Info required for App Diagnostics using RPC Client.
 * @param appIndex - OTT Application Index.
 * @param appName - OTT Application Name.
 * @param appVersion - OTT Application Version.
 * @param appMetadata - OTT Application Metadata like ESN Information.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMRPCClient::setOttAppDiagInfo(uint8_t appIndex, QString appName,
                                                    QString appVersion, QString appMetadata)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS status = ERROR; //Return Status of AppEngine Client API's
    PREINTOTTAPPS_DIAG_INFO ottAppDiagInfo;

    memset(&ottAppDiagInfo, 0, sizeof(ottAppDiagInfo));

    do
    {
        /* Validate App Index */
        if (appIndex >= EPGE_MAX_PRE_INT_OTT_APPLICATION)
        {
            qWarning() << "InValid OTT App Index: " << appIndex;
            break;
        }

        /* Validate App Information */
        if ((true == appName.isEmpty()) || (true == appVersion.isEmpty()))
        {
            qWarning() << "InValid OTT App Info for appIndex: " << appIndex;
            break;
        }

        /* Copy App Information to Destination Buffer */
        strncpy_s((char *)ottAppDiagInfo.app_name, ENG_MAX_PREINTOTTAPP_NAME_LENGTH, appName.toUtf8().constData(), strnlen_s(appName.toUtf8().constData(), (ENG_MAX_PREINTOTTAPP_NAME_LENGTH - 1)));
        strncpy_s((char *)ottAppDiagInfo.app_version, ENG_MAX_PREINTOTTAPP_VERSION_LENGTH, appVersion.toUtf8().constData(), strnlen_s(appVersion.toUtf8().constData(), (ENG_MAX_PREINTOTTAPP_VERSION_LENGTH - 1)));

        /* Right Now App Meta Info is not mandatory, so copy only if its available */
        if (false == appMetadata.isEmpty())
        {
            strncpy_s((char *)ottAppDiagInfo.app_metadata, ENG_MAX_PREINTOTTAPP_METADATA_LENGTH, appMetadata.toUtf8().constData(), strnlen_s(appMetadata.toUtf8().constData(), (ENG_MAX_PREINTOTTAPP_METADATA_LENGTH - 1)));
        }

        /* Set PreIntegrated OTT App Info via AppEngine RPC Client */
        status = ENGAPIDiagnosticsSetPreIntOTTAppInfo((UBYTE) appIndex, &ottAppDiagInfo);
        if (OK == status)
        {
            qInfo() << "Successfully Set OTT App Info via AppEngine RPC Client.";
            retStatus = AFM_STATUS_SUCCESS;
        }
        else
        {
            qWarning() << "Failed to Set OTT App Info via AppEngine RPC Client. Status: " << status;
        }
    } while (0);

    return retStatus;
}


/**
 * @brief changeSTBSettings() - Request to change STB settings.
 * @param settingName - Name of the setting
 * @param settingValue - Value of the setting
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMRPCClient::changeSTBSettings(QString settingName, QString settingValue)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS status = ERROR; //Return Status of AppEngine Client API's
    SettingsAndSystemStatusUtils settingNSysStatusUtil = SettingsAndSystemStatusUtils(); //Settings Util
    SETTING_PARAM stbSetting = {SETTING_TYPE_INVALID, {0}};

    do
    {
        /* Check if Valid Setting is received */
        if (true == settingName.isEmpty())
        {
            qWarning() << "Invalid Setting Name:" << settingName;
            break;
        }

        /* Validate Setting Value */
        if (false == settingNSysStatusUtil.isValidSysSettingValue(settingName, settingValue))
        {
            qWarning() << "Invalid Supported Settings Value:" << settingValue
                       << " for the given Setting:" << settingName;
            break;
        }

        /* Update based on STB Setting */
        /* Right Now only Volume Level & Mute State are updated back to STB */
        if (0 == QString::compare(settingName, XAPP_SETTINGS_NAME_VOLUMELEVEL, Qt::CaseSensitive))
        {
            /* Convert Volume Level in String to Unsigned Integer Value */
            bool isUShortValue = false;
            uint8_t volumeLvl = settingValue.toUShort(&isUShortValue);
            if (false == isUShortValue)
            {
                qWarning() << "Invalid Volume Level. Failed to Update STB Volume Level";
                break;
            }

            qInfo() << "settingName:" << settingName << " Volume Level:" << volumeLvl;
            stbSetting.setting_type = SETTING_TYPE_VOLUME;
            stbSetting.param.volume = volumeLvl;
        }
        else if (0 == QString::compare(settingName, XAPP_SETTINGS_NAME_MUTESTATE, Qt::CaseSensitive))
        {
            /* Check Mute State String is of Boolean Value */
            if (false == QVariant(settingValue).canConvert(QMetaType::Bool))
            {
                qWarning() << "Invalid Mute State. Failed to Update STB Mute State";
                break;
            }

            /* Convert Mute State in String to Boolean Value */
            bool muteState = QVariant(settingValue).toBool();
            qInfo() << "settingName:" << settingName << " MuteState:" << muteState;

            stbSetting.setting_type = SETTING_TYPE_MUTE;
            stbSetting.param.mute_status = (true == muteState)? (BOOLEAN)TRUE : (BOOLEAN)FALSE;
        }
        else
        {
            qInfo() << "Ignoring Setting:" << settingName << " as its not required to be updated in STB.";
            break;
        }

        /* Now Update the STB Setting */
        status = ENGAPIPREINTOTTAPPApplySettings(&stbSetting);
        if (OK != status)
        {
            qWarning() << "Failed to set STB Setting:" << stbSetting.setting_type << " to " << settingValue;
            break;
        }

        qInfo() << "Successfully Updated STB Setting:" << stbSetting.setting_type << " to " << settingValue;
        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
* @brief initAppEngineRPCClient() - Initializes AppEngine RPC Client for Application Framework Manager.
* @param None.
* @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
*/
eAFM_Status AFMRPCClient::initAppEngineRPCClient(void)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS status = ERROR; //Return Status of AppEngine Client API's

    /* Initialize AppEngine RPC Client for AFM Process */
    status = APPENGRPCCLIENT_Init((unsigned char*)AFM_PROCESS_NAME);

    if (OK == status)
    {
        qInfo() << "Successfully Initialized AppEngine RPC Client.";
        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qWarning() << "Failed to Initialize AppEngine RPC Client. Status: " << status;
    }

    return retStatus;
}


/**
* @brief termAppEngineRPCClient() - Destroys AppEngine RPC Client of Application Framework Manager.
* @param None.
* @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
*/
eAFM_Status AFMRPCClient::termAppEngineRPCClient(void)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS status = ERROR; //Return Status of AppEngine Client API's

    /* Terminate AppEngine RPC Client for AFM Process */
    status = APPENGRPCCLIENT_Exit();

    if (OK == status)
    {
        qInfo() << "Successfully Terminated AppEngine RPC Client.";
        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qWarning() << "Failed to Exit AppEngine RPC Client. Status:" << status;
    }

    return retStatus;
}


/**
* @brief registerOttAppsResetCallback() - Register OTT Apps Reset Callback via AFM RPC AppEngine Client.
* @param None.
* @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
*/
eAFM_Status AFMRPCClient::registerOttAppsResetCallback()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS status = ERROR; //Return Status of AppEngine API's

    /* Register OTT Apps Reset Callback via AFM RPC AppEngine Client */
    status = ENGAPIPREINTOTTAPPRegisterResetHandler(resetOttAppsCallback);

    if (OK == status)
    {
        qInfo() << "Sucessfully Registered Apps Reset callback via AppEngine RPC Client.Status:" << status;
        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qWarning() << "Failed to Apps Reset Registered callback via AppEngine RPC Client.Status: " << status;
    }

    return retStatus;
}

/**
* @brief deRegisterOttAppsResetCallback() - De Register OTT Apps Reset Callback via AFM RPC AppEngine Client.
* @param None.
* @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
*/
eAFM_Status AFMRPCClient::deRegisterOttAppsResetCallback()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS status = ERROR; //Return Status of AppEngine API's

    /* De-Register OTT Apps Reset Callback via AFM RPC AppEngine Client. */
    status = ENGAPIPREINTOTTAPPDeRegisterResetHandler();

    if (OK == status)
    {
        qInfo() << "Sucessfully De-Registered Apps Reset callback via AppEngine RPC Client.Status: " << status;
        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qWarning() << "Failed to De-Registered Apps Reset callback via AppEngine RPC Client.Status: " << status;
    }

    return retStatus;
}


/**
 * @brief resetOttAppsCallback() - Register OTT Apps Reset Callback.
 * @param None.
 * @return None.
 */
void AFMRPCClient::resetOttAppsCallback(void)
{
    AppResetInterface* pAppResetInterfaceInst = AppResetInterface::getInstance();

    if (NULL != pAppResetInterfaceInst)
    {
        /* Internal OTT Aps Reset Callback */
        pAppResetInterfaceInst->resetOttAppsCallback();
    }
    else
    {
        qWarning() << "Failed to Create AppResetInterface Instance";
    }
}


/**
 * @brief notifyOttAppsResetStatusAck() - Acknowledge App Reset status via AppEngine RPC Client
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMRPCClient::notifyOttAppsResetStatusAck()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS status = ERROR; //Return Status of AppEngine API'sd

    /* Acknowledge OTT Apps Reset status via AppEngine RPC Client */
    status = ENGAPIPREINTOTTAPPAcknowledgeResetStatus();

    if (OK == status)
    {
        retStatus = AFM_STATUS_SUCCESS;
        qInfo() << "Sucess to acknowledge Apps Reset status via AppEngine RPC Client. Status: " << status;
    }
    else
    {
        qWarning() << "Failed to acknowledge Apps Reset status via AppEngine RPC Client. Status: " << status;
    }

    return retStatus;
}

/**
 * @brief isAppLaunchAllowed() - Requesting whether App Launch is allowed or not
 *                               for both Normal and Boot on Suspend via AppEngine RPC Client
 * @param appName - Name of the application to launch.
 * @param launchFailureReason - Launch failure reason.
 * @param isBootOnSuspendLaunch - bool value of boot on suspend launch and normal launch.
 * @return true for Launch allowed  & false for Launch not allowed
 */
bool AFMRPCClient::isAppLaunchAllowed(QString appName, int &launchFailureReason, bool isBootOnSuspendLaunch)
{
    bool retIsLaunchAllowed = false; //Return value of this API
    BOOLEAN isLaunchAllowed = (BOOLEAN)FALSE;
    STATUS status = ERROR; //Return Status of AppEngine API
    OTTAPP_DENIAL_REASON ottAppFailReason = OTTAPP_DENIAL_REASON_NONE;

    qTrace() << "appName: " << appName << " isBootOnSuspendLaunch flag: " << isBootOnSuspendLaunch;
    do
    {
        /* Validate App Information */
        if (true == appName.isEmpty())
        {
            qWarning() << "AppName is Empty ";
            break;
        }

        /* Request to get the OTT Apps launch allowed status via AppEngine RPC Client */
        if (isBootOnSuspendLaunch)
        {
            status = ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed(&isLaunchAllowed,
                                                               &ottAppFailReason,
                                                               appName.toUtf8().constData());
        }
        else
        {
            status = ENGAPIPREINTOTTAPPIsLaunchAllowed(&isLaunchAllowed,
                                                        &ottAppFailReason,
                                                        appName.toUtf8().constData());
        }

        if (OK != status)
        {
            qWarning() << "Failed to get Launch allowed status for AppName: " << appName
                       << " via AppEngine RPC Client Status: " << status;
            break;
        }

        if (TRUE != isLaunchAllowed)
        {
            tRPC_AppLaunchDenialReasonMap appLaunchDenialReasonMap[] = RPC_APP_LAUNCH_DENIAL_REASON_ID_MAP;
            uint32_t numOfFailReasons = sizeof(appLaunchDenialReasonMap)/sizeof(appLaunchDenialReasonMap[0]);
            launchFailureReason = AFM_APP_LAUNCH_DENIAL_REASON_UNKNOWN; //Set Default Reason

            /* For the given OTT App Fail Reason, find the AFM Mapped value */
            for (uint32_t reasonIdx = 0; reasonIdx < numOfFailReasons; reasonIdx++)
            {
                if (ottAppFailReason == appLaunchDenialReasonMap[reasonIdx].m_rpcAppLaunchDenialReason)
                {
                    launchFailureReason = appLaunchDenialReasonMap[reasonIdx].m_appLaunchDenialReason;
                    qDebug() << "Found the Mapping for App Fail Reason:" << launchFailureReason;
                    break;
                }
            }
            qWarning() << "Launch Not Allowed for AppName: " << appName
                       << " due to Failure Reason: " << launchFailureReason;
            break;
        }

        retIsLaunchAllowed = true;
        qInfo() << "Successfully got the Launch allowed for AppName: " << appName
                << " via AppEngine RPC Client. Status: " << status;
    } while(0);
    return retIsLaunchAllowed;
}

/**
 * @brief setOTTAppFocusState() - Sets the focus state of OTT Apps via AppEngine RPC Client.
 * @param ottAppFocusStatus - bool value true when app in foucs and false when app not in focus.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMRPCClient::setOTTAppFocusState(bool ottAppFocusStatus)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    STATUS apiStatus = ERROR; //Return Status of AppEngine API
    BOOLEAN ottAppInFocus = (BOOLEAN)FALSE;

    qTrace() << " OttApp Focus status: " << ottAppFocusStatus;

    /* Convert bool to Boolean Value */
    if (false != ottAppFocusStatus)
    {
        ottAppInFocus = (BOOLEAN)TRUE;
    }

    /* Set OTT App focus status via AppEngine RPC Client */
    apiStatus = ENGAPIPREINTOTTAPPSetOTTAppActiveStatus(ottAppInFocus);

    if (OK == apiStatus)
    {
        retStatus = AFM_STATUS_SUCCESS;
        qInfo() << "Sucessfully set the App focus as " << ottAppFocusStatus
                << " to Appengine via AppEngine RPC Client with Api Status: " << apiStatus;
    }
    else
    {
        qWarning() << "Failed to set the App focus as " << ottAppFocusStatus
                   << " to Appengine via AppEngine RPC Client with Api Status: " << apiStatus;
    }

    return retStatus;
}

/**
 * @brief setOTTAppState() - Sets the state of the OTT App via AppEngine RPC Client.
 * @param ottAppName - Name of the OTT App.
 * @param ottAppStatue - Current State of the OTT App.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMRPCClient::setOTTAppState(QString ottAppName, eAFM_AppState ottAppState)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    tRPC_AppStateMap appStateMap[] = RPC_APP_STATE_MAP;
    uint32_t numOfAppStates = sizeof(appStateMap)/sizeof(appStateMap[0]);
    uint32_t rpcAppState = PREINTOTTAPPS_APP_STATE_KILLED; //Set Default State
    STATUS status = ERROR; //Return Status of AppEngine API

    qTrace() << "appName: " << ottAppName << " appState: " << ottAppState;

    do
    {
        /* Validate App Name */
        if (true == ottAppName.isEmpty())
        {
            qWarning() << "AppName is Empty ";
            break;
        }

        /* For the given OTT App State, find the Mapped value */
        for (uint32_t stateIdx = 0; stateIdx < numOfAppStates; stateIdx++)
        {
            if (ottAppState == appStateMap[stateIdx].m_appState)
            {
                rpcAppState = appStateMap[stateIdx].m_rpcAppState;
                qDebug() << "Found the Mapping for App State:" << rpcAppState;
                retStatus = AFM_STATUS_SUCCESS;
                break;
            }
        }

        /* Return if no Valid App State Mapping is Found */
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to find Valid Mapping for State:" << ottAppState
                       << " for App:" << ottAppName;
            break;
        }

        status = ENGAPIPREINTOTTAPPSetOTTAppState(ottAppName.toUtf8().constData(), rpcAppState);
        if (OK != status)
        {
            qWarning() << "Failed to set App State as " << rpcAppState << " for App:" << ottAppName
                       << " to Appengine via AppEngine RPC Client with Api Status: " << status;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        qInfo() << "Sucessfully set App State as " << rpcAppState << " for App:" << ottAppName
                << " to Appengine via AppEngine RPC Client.";
    } while(0);

    return retStatus;
}

/**
 * @brief getPinErrorSring() - maps and returns error string
 * @param errStatus - app engine error to map.
 * @return QString  - error string
 */
QString AFMRPCClient::getPinErrorSring(uint32_t errStatus)
{
    QString errString = QString();

    switch(errStatus)
    {
        case PINMAN_STATUS_WRONG_PIN:
            errString = AFM_VERIFY_PIN_STATUS_WRONG_PIN;
        break;

        case PINMAN_STATUS_PIN_LOCKED:
            errString = AFM_VERIFY_PIN_STATUS_PIN_LOCKED;
        break;

        case PINMAN_STATUS_INVALID_PIN_TYPE:
            errString = AFM_VERIFY_PIN_STATUS_INVALID_PIN_TYPE;
        break;

        case PINMAN_STATUS_LOCK_NOT_SUPPORTED:
            errString = AFM_VERIFY_PIN_STATUS_LOCK_NOT_SUPPORTED;
        break;

        default:
            errString = AFM_VERIFY_PIN_UNKNOWN_ERROR;
    }

    qInfo() << "error string " << errString << "for error status " << errStatus;
    return errString;
}

/**
 * @brief verifyPin() - request to validate pin
 * @param pin - pin to validate.
 * @param errStatus - validation status in string
 * @param errMessage - error string if errStatus is not OK
 */
eAFM_Status AFMRPCClient::verifyPin(QString pin,
                                    QString &errStatus,
                                    QString &errMessage)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;
    STATUS apiStatus = ERROR;

    do
    {
        if (true == pin.isEmpty())
        {
            qWarning() << "pin is Empty ";
            break;
        }

        qTrace() << "verifyPin pin: " << pin;

        apiStatus = ENGAPIPinManVerify(GENERIC_PIN_TYPE_CARD,
                        (unsigned char *)pin.toUtf8().constData(),
                        (USHORT)pin.length(), (BOOLEAN)FALSE);

        if (apiStatus == OK)
        {
            errStatus = AFM_VERIFY_PIN_SUCCESS;
            errMessage = "";
        }
        else
        {
            errStatus = AFM_VERIFY_PIN_NOT_OK;
            errMessage = getPinErrorSring((uint32_t)apiStatus);
        }

        retStatus = AFM_STATUS_SUCCESS;
        qInfo() << "pin validation status from AppEngine RPC Client. Status: " << apiStatus;

    } while(0);

    return retStatus;
}

/**
 * @brief getProvisionStatus() - Gets the current provision status from core
 * @param ottAppName - Name of the OTT App.
 * @return QString : Provision status string
 * @return QString : Provision error code string
 */
eAFM_Status AFMRPCClient::getProvisionStatus(QString ottAppName,QString &provStatus, QString &provErrorCode)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; /*Return Status of this API*/
    STATUS apiStatus = ERROR; /*Return Status of AppEngine API*/
    UBYTE prov_status[PROVISION_ERROR_CODE_LEN_MAX] = "";
    UBYTE prov_error_code[PROVISION_ERROR_CODE_LEN_MAX] = "";

    qTrace() << "getProvisionStatus appName: " << ottAppName;

    do
    {
        /* Validate App Name */
        if (true == ottAppName.isEmpty())
        {
            qWarning() << "AppName is Empty ";
            break;
        }

        apiStatus = ENGAPIPREINTOTTAPPGetProvStatus(ottAppName.toUtf8().constData(),prov_status,prov_error_code);
        if (apiStatus == OK)
        {
            retStatus = AFM_STATUS_SUCCESS;
            provStatus = QString((const char*)prov_status);
            provErrorCode = QString((const char*)prov_error_code);
            break;
        }
        else
        {
            qWarning() << "Failed to get provision status for:" << ottAppName;
        }

    }while(0);

    qInfo() << "getProvisionStatus exit stat: " << retStatus <<" prov status: " << provStatus <<" prov_err_code: " << provErrorCode;
    return retStatus;
}

}

/* AFMRPCClient.cpp */
