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
* =====================
* AFMConfiguration.cpp
* =====================
* @brief This Class defines the configuration used by Application Framework Manager
*        The Configuration include xAppHelper Priority, System HotKeys, System Settings,
*        System Status Notifications, Pre Integrated OTT Apps to be Suspended OnBootUp.
*/

#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QTextStream>

#include "cmaflogger.h"
#include "AFMConfiguration.h"
#include "AFMConfigDefs.h"
#include "AFMKeyDefs.h"
#include "AFMUtils.h"
#include "SettingsAndSystemStatusUtils.h"

#ifdef ENABLE_AVS
#include "AFMVCDefs.h"
#endif

namespace cmaf_appframeworkmgr
{

/*
 **************************************************************************
 * Function Definitions
 **************************************************************************
 */

AFMConfiguration::AFMConfiguration():
    m_appHelperPrio(0)
{
    qDebug() << "AFMConfiguration::AFMConfiguration getting constructed here ";
    m_exitOnSysStatus = QMap<int, QString>();
    m_supportedKeys = QMap<uint32_t, uint32_t>();
    m_sysHotKeys = QList<uint32_t>();
    m_supportedSysSettings = QStringList();
    m_supendOnBootUpApps = QList<int>();
    m_xApps = QMap<int, QList<int> >();
    m_keyActionMap = QMap<int, QString>();
    m_isAppProvisionSupported = false;
#ifdef ENABLE_AVS
    m_vcConfigJsonArray = QJsonArray();
#endif
    m_maxNumOfOttXAppsAlive = AFM_DEFAULT_MAX_NUM_OF_OTT_XAPPS_ALIVE;
}

AFMConfiguration::~AFMConfiguration()
{
    qDebug() << "AFMConfiguration::~AFMConfiguration: terminating ";
}

/**
 * @brief load - Loads all the configuration data related to Application Framework Manager.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMConfiguration::loadData()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of API
    eAFM_Status status = AFM_STATUS_FAILED;  //Status of the called API's

    /* Read & Parse User Key Map Config Data */
    m_supportedKeys = readAndParseUserKeyMapConfigData();
    if (false == m_supportedKeys.isEmpty())
    {
        qInfo() << "Successfully Read & Parsed User Key Map Config Data. Keys Count:"
                << m_supportedKeys.count();

        /* Read & Parse AFM Config Data */
        status = readAndParseAFMConfigData();
        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << "Successfully Read & Parsed AFM Config Data";
            retStatus = AFM_STATUS_SUCCESS;
        }
        else
        {
            qWarning() << "Failed to Read & Parse AFM Config Data";
            //Clear user key map config data
            m_supportedKeys.clear();
        }
    }
    else
    {
        qWarning() << "Failed to Read & Parse User Key Map Config Data.";
    }

    return retStatus;
}


/**
 * @brief resetData - resets all the configuration data related to Application Framework Manager.
 * @param None.
 * @return None.
 */
void AFMConfiguration::resetData()
{
    qDebug() << "Resetting all AFM configuration data";
    m_appHelperPrio = 0;
    m_maxNumOfOttXAppsAlive = AFM_DEFAULT_MAX_NUM_OF_OTT_XAPPS_ALIVE;
    m_exitOnSysStatus.clear();
    m_supportedKeys.clear();
    m_sysHotKeys.clear();
    m_supportedSysSettings.clear();
    m_supendOnBootUpApps.clear();
    m_xApps.clear();
    m_supportedKeys.clear();
    m_keyActionMap.clear();
}

#ifdef ENABLE_AVS
/**
 * @brief ValidateAndGetAFMActionConfig - Validates if the action provided in config
          for the corresponding input config values is proper
 * @param compositeData - composite input values formed from vc input config info
 * @param afmAction - target action
 * @return Returns true if the target action for the input config values is valid
 */
bool AFMConfiguration::validateActionFieldsForInputConfigVal(QString compositeData, QString afmAction)
{
    bool isValidTargetAction = false;

    tAFM_VCNotifyValidationInfoMap vcCompActionMap[] = AFM_VC_NOTIFY_DATA_APP_ACTION_MAP;

    qDebug() << "AFMConfiguration::validateActionFieldsForInputConfigVal : compositeData"<< compositeData;
    qDebug() << "AFMConfiguration::validateActionFieldsForInputConfigVal : afmAction"<< afmAction;

    for(int ind=0; ind < (sizeof(vcCompActionMap)/sizeof(vcCompActionMap[0])); ind++)
    {
        qDebug() << "AFMConfiguration::validateActionFieldsForInputConfigVal : vcCompActionMap[ind].vcInputInfoVal "<<  vcCompActionMap[ind].vcInputInfoVal ;
        qDebug() << "AFMConfiguration::validateActionFieldsForInputConfigVal : vcCompActionMap[ind].afmAction "<< vcCompActionMap[ind].afmAction    ;

        if ((compositeData == vcCompActionMap[ind].vcInputInfoVal) &&
            (afmAction == vcCompActionMap[ind].afmAction))
        {
            isValidTargetAction = true;
            break;
        }
    }
    return isValidTargetAction;
}

/**
 * @brief ValidateAndGetAFMActionConfig - checks if the target action configurations are valid
 * @param afmActionConfigJsonObj - target action related cofiguration
 * @param notificationTarget - name of the app which need to take corresponding action
 * @param afmAction - target action
 * @param targetActionParams - params for the target action
 * @return Returns true if the target action configuration is valid, false otherwise
 */
bool AFMConfiguration::ValidateAndGetAFMActionConfig(QJsonObject afmActionConfigJsonObj, QString & notificationTarget,
                                                                  QString & afmAction, QString & targetActionParams)
{
    bool isValidAFMActionConfig = false;

    qDebug() << "AFMConfiguration::ValidateAndGetAFMActionConfig " << afmActionConfigJsonObj;

    do  {
            if ((false == afmActionConfigJsonObj.contains(AFM_CONFIG_VC_NOTIFICATION_KEY_TARGET_TYPE_TOKEN)))
            {
                qWarning() << AFM_CONFIG_VC_NOTIFICATION_KEY_TARGET_TYPE_TOKEN <<  "field not present in config";
                break;
            }
            notificationTarget = afmActionConfigJsonObj[AFM_CONFIG_VC_NOTIFICATION_KEY_TARGET_TYPE_TOKEN].toString();

            if (notificationTarget == AFM_CONFIG_VC_NOTIFICATION_VALUE_TARGET_TYPE_DEPENDENT_APP_TOKEN)
            {
                if ((false == afmActionConfigJsonObj.contains(AFM_CONFIG_VC_NOTIFICATION_KEY_DEPENDENT_APP_NAME_TOKEN)))
                {
                    qWarning() << AFM_CONFIG_VC_NOTIFICATION_KEY_TARGET_TYPE_TOKEN <<  "field not present in config";
                    break;
                }
            }

            if ((false == afmActionConfigJsonObj.contains(AFM_CONFIG_AFM_ACTION_TOKEN)))
            {
                qWarning() << AFM_CONFIG_AFM_ACTION_REQUIRED_TOKEN <<  "field not present in config";
                break;
            }
            afmAction = afmActionConfigJsonObj[AFM_CONFIG_AFM_ACTION_TOKEN].toString();

            if ((false == afmActionConfigJsonObj.contains(AFM_CONFIG_VC_NOTIFICATION_KEY_PARAMS_TOKEN)))
            {
                qWarning() << AFM_CONFIG_VC_NOTIFICATION_KEY_PARAMS_TOKEN <<  "field not present in config";
                break;
            }
            targetActionParams = afmActionConfigJsonObj[AFM_CONFIG_VC_NOTIFICATION_KEY_PARAMS_TOKEN].toString();

            if ((true == notificationTarget.isEmpty()) ||
                (true == afmAction.isEmpty()) ||
                (true == targetActionParams.isEmpty()) )
            {
                qWarning() << "Value of afm action in not valid";
                break;
            }

            isValidAFMActionConfig = true;
    }while(0);

    return isValidAFMActionConfig;
}

/**
 * @brief ValidateVCInputConfigAndFormCompData - Checks if the input config field names are valid
 * @param vcInputInfoJsonObj - Voice controller input configuration
 * @param compDataToBeMatched - Composite data formed from the valid input config values
 * @return Returns true if the target action for the input config values is valid
 */
bool AFMConfiguration::ValidateVCInputConfigAndFormCompData(QJsonObject vcInputInfoJsonObj, QString & compDataToBeMatched)
{
    QString supportedVCNotificationData[] = AFM_VC_VALID_NOTIFICATION_FIELDS;
    int numOfSupportedVCNotificationData = sizeof(supportedVCNotificationData)/sizeof(supportedVCNotificationData[0]);
    QList<QString> keyList = vcInputInfoJsonObj.keys();
    bool isValidInputConfig = false;
    int ind = 0;

    qDebug() << "AFMConfiguration::ValidateVCInputConfigAndFormCompData " << vcInputInfoJsonObj;
    qDebug() << "AFMConfiguration::ValidateVCInputConfigAndFormCompData::keyList " << keyList;

    foreach (const QString &key, keyList)
    {
        for (ind=0; ind < numOfSupportedVCNotificationData; ind++)
        {
            qDebug() << "AFMConfiguration::key " << key;
            qDebug() << "AFMConfiguration::supportedVCNotificationData " << supportedVCNotificationData[ind];

            if(key != supportedVCNotificationData[ind])
            {
                continue;
            }
            else
            {
                isValidInputConfig = true;

                if(!(compDataToBeMatched.isEmpty()))
                    compDataToBeMatched.append("_");

                compDataToBeMatched.append(vcInputInfoJsonObj[supportedVCNotificationData[ind]].toString());
                break;
            }
        }
        if (ind == numOfSupportedVCNotificationData)
        {
            isValidInputConfig = false;
            break;
        }
    }
    return isValidInputConfig;
}
#endif

/**
 * @brief readAndParseUserAFMConfigData - Reads, parses & stores App Framework Mgr Config Data,
 *        which provides HDI to CDI Key Mapping for given platform.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMConfiguration::readAndParseAFMConfigData()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;  //Status of the called API's
    QJsonObject configJsonData; //Contains Config Data of App Framework Mgr

    /* Read Config Data from AFM Config File */
    configJsonData = readAFMConfigData();
    if (false == configJsonData.isEmpty())
    {
        qInfo() << "Successfully Read AFM Config Data";

        /* Parse Config Data from AFM Config File */
        status = parseAFMConfigData(configJsonData);
        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << "Successfully Parsed AFM Config Data";
            retStatus = AFM_STATUS_SUCCESS;
        }
        else
        {
            qWarning() << "Failed to Parse AFM Config Data";
        }
    }
    else
    {
        qWarning() << "Failed to Read AFM Config Data file";
    }

    return retStatus;
}


/**
 * @brief readAFMConfigData - Reads App Framework Mgr Config Data,
 *        which includes supported App Key List, App Exit Keys List,
 *        App Supported System Settings & System Notifications.
 * @param None.
 * @return Returns Parsed Json Config Data on Success &
 *                 Empty Json Config Data on Failure.
 */
QJsonObject AFMConfiguration::readAFMConfigData()
{
    QString configFileName = AFM_CONFIG_FILE_PATH; // Variable holding AFM config File Name
    QJsonObject configJsonObj = QJsonObject(); // Return variable holding JSON Config Data

    configFileName.append(AFM_CONFIG_FILE_NAME);

    qTrace() << "Read AFM Config File:" << configFileName;

    /* Read Data from AFM Config File */
    configJsonObj = readConfigData(configFileName);
    if (true == configJsonObj.isEmpty())
    {
        qWarning() << "Error parsing config file: " << configFileName;
    }
    else
    {
        qInfo() << "Successfully read Config Data";
    }

    return configJsonObj;
}

#ifdef ENABLE_AVS
/**
 * @brief  parseVCNotificationConfig - Parses VC Config Data
 * @param  vcConfigJson - voice controller configuration
 * @return Returns Valid Json array (with VC input config and corresponding App action)
           on Success & Empty JSon array on failure.
 */
QJsonArray AFMConfiguration::parseVCNotificationConfig(QJsonArray vcConfigJsonArray)
{
    QJsonArray vcConfigDataJsonArray = QJsonArray();
    QString compDataForMatch = QString();
    QJsonObject vcInputInfoJsonObj = QJsonObject();
    eAFM_Status status = AFM_STATUS_FAILED;

    qDebug() << "VC Notification config Array Json = " << vcConfigJsonArray;

    do
    {
        /* Check if Json Array data is valid */
        if (true == vcConfigJsonArray.isEmpty())
        {
            qWarning() << "Empty VC Notification config";
            break;
        }

        foreach (const QJsonValue &vcNotificationJsonVal, vcConfigJsonArray)
        {
            status = AFM_STATUS_FAILED;

            if (false == vcNotificationJsonVal.isObject())
            {
                qWarning() << "Invalid VC Notification Json Value:"
                           << vcNotificationJsonVal;
                break;
            }

            QJsonObject vcNotificationJsonObj = vcNotificationJsonVal.toObject();

            /**********************************************************
                Fetch VC configurations which are one of the factors
                based on which corresponding AFM action taken
            **********************************************************/
            if ((false == vcNotificationJsonObj.contains(AFM_CONFIG_VC_INPUT_INFO_TOKEN)) ||
                (false == vcNotificationJsonObj[AFM_CONFIG_VC_INPUT_INFO_TOKEN].isObject()))
            {
                qWarning() << "Could not find vcinput info configuration" ;
                break;
            }

            vcInputInfoJsonObj = vcNotificationJsonObj[AFM_CONFIG_VC_INPUT_INFO_TOKEN].toObject();
            qDebug() << "VC Input Info config = " << vcInputInfoJsonObj;

            if ((false == vcNotificationJsonObj.contains(AFM_CONFIG_AFM_ACTION_REQUIRED_TOKEN)) ||
                (false == vcNotificationJsonObj[AFM_CONFIG_AFM_ACTION_REQUIRED_TOKEN].isObject()))
            {
                qWarning() << "Could not find AFM Action info configuration" ;
                break;
            }

            /*********************************************
                Validate the VC configuration and
                form command related input config data
            *********************************************/
            if (true == ValidateVCInputConfigAndFormCompData(vcInputInfoJsonObj, compDataForMatch))
            {
                QJsonObject afmActionInfo = vcNotificationJsonObj[AFM_CONFIG_AFM_ACTION_REQUIRED_TOKEN].toObject();
                qDebug() << "AFM Action Info config = " << afmActionInfo;

                QString notificationTarget, afmAction, targetActionParams;

                /*********************************************
                    Validate the AFM action configuration
                    and fetch action related config data
                **********************************************/
                if (true == ValidateAndGetAFMActionConfig(afmActionInfo, notificationTarget,
                                                            afmAction, targetActionParams))
                {
                    /*********************************************
                        Validate if the AFM action for the combined
                        given input config values is proper
                    **********************************************/
                    bool isValidTargetAction = validateActionFieldsForInputConfigVal(compDataForMatch, afmAction);

                    if (true == isValidTargetAction)
                    {
                        vcConfigDataJsonArray.append(vcNotificationJsonVal);
                        qDebug() << "vcConfigDataJsonArray : " << vcConfigDataJsonArray;
                        qDebug() << "vcNotificationJsonVal : " << vcNotificationJsonVal;
                        qDebug() << "vcConfigJsonArray : " << vcConfigJsonArray;
                        status = AFM_STATUS_SUCCESS;

                    }
                    else
                    {
                        qWarning() << "Could not form the valid VC config data";
                        break;
                    }
                }
            }
            compDataForMatch.clear();
        }
        if (AFM_STATUS_FAILED == status)
        {
            for(int ind=0; ind<vcConfigDataJsonArray.size(); ind++)
            {
                vcConfigDataJsonArray.removeAt(ind);
            }
        }
    } while(0);

    return vcConfigDataJsonArray;
}
#endif

/**
 * @brief parseAFMConfigData - Parses App Framework Mgr Config Data,
 *        which includes supported App Key List, App Exit Keys List,
 *        App Supported System Settings & System Notifications.
 * @param configJsonData - Config Data in Json Format.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMConfiguration::parseAFMConfigData(QJsonObject configJsonData)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   // Parse Status
    QList<int> ottXApps = QList<int> (); // List of Pre-Integrated OTT Apps
    QList<int> sysXApps = QList<int> (); // List of Pre-Integrated Sys Apps

    do
    {
        /* Check if Config Json is not Empty */
        if (true == configJsonData.isEmpty())
        {
            qWarning() << "Invalid Config data";
            break;
        }

        /* Validate & Parse App Helper Priority */
        /* App Helper Priority is optional. Ignore if not available */
        if ((false == configJsonData.contains(AFM_CONFIG_APPHELPER_PRIO_TOKEN)) ||
             (true == configJsonData[AFM_CONFIG_APPHELPER_PRIO_TOKEN].isNull()))
        {
            qWarning() << "Invalid Config data";
        }
        else
        {
            m_appHelperPrio = configJsonData[AFM_CONFIG_APPHELPER_PRIO_TOKEN].toInt();
            qInfo() << "App Helper Priority:" << m_appHelperPrio;
        }

        /* Validate & Parse Max Num of OTT XApps Alive Section */
        /* MaxNumOfOttXAppsAlive is optional.If not configured then default value to be applied */
        if ((false == configJsonData.contains(AFM_CONFIG_MAX_NUM_OF_OTT_XAPPS_ALIVE_TOKEN)) ||
             (true == configJsonData[AFM_CONFIG_MAX_NUM_OF_OTT_XAPPS_ALIVE_TOKEN].isNull()))
        {
            qWarning() << "Default Value of 1 is set for MaxNumOfOttXAppsAlive";
        }
        else
        {
            m_maxNumOfOttXAppsAlive = configJsonData[AFM_CONFIG_MAX_NUM_OF_OTT_XAPPS_ALIVE_TOKEN].toInt();
            qInfo() << "Max Num of OTT XApps Alive:" << m_maxNumOfOttXAppsAlive;
        }

        /* Validate & Parse System Hot Key List Section */
        if ((false == configJsonData.contains(AFM_CONFIG_SYS_HOT_KEYS_TOKEN)) ||
             (false == configJsonData[AFM_CONFIG_SYS_HOT_KEYS_TOKEN].isArray()))
        {
            qWarning() << "Invalid System Hot Key List data";
            break;
        }

        QJsonArray hotKeyListJson = configJsonData[AFM_CONFIG_SYS_HOT_KEYS_TOKEN].toArray();
        QList<uint32_t> validHotKeyList = parseKeyConfigData(hotKeyListJson);
        if (true == validHotKeyList.isEmpty())
        {
            qWarning() << "Failed to Parse & Validate System Hot key Config Data";
            break;
        }

        qDebug() << "Valid System Hot key List = " << validHotKeyList;
        m_sysHotKeys << validHotKeyList;

        /* Parse Key and Action map */
        m_keyActionMap = parseKeyActionMapConfigData(configJsonData);
        if (true == m_keyActionMap.isEmpty())
        {
            qWarning() << "Failed to Parse KeyAction map Data";
            break;
        }

        /* Validate & Parse Settings List Section */
        if ((false == configJsonData.contains(AFM_CONFIG_SYS_SETTINGS_TOKEN)) ||
             (false == configJsonData[AFM_CONFIG_SYS_SETTINGS_TOKEN].isArray()))
        {
            qWarning() << "Invalid Settings List data";
            break;
        }

        QJsonArray settingsListJson = configJsonData[AFM_CONFIG_SYS_SETTINGS_TOKEN].toArray();
        QStringList validSettingList = parseSettingsConfigData(settingsListJson);
        if (true == validSettingList.isEmpty())
        {
            qWarning() << "Failed to Parse & Validate Settings Config Data";
            break;
        }

        qDebug() << "Valid Settings List = " << validSettingList;
        m_supportedSysSettings << validSettingList;

        /* Validate & Parse System Status List Section */
        if ((false == configJsonData.contains(AFM_CONFIG_SYS_STATUS_TOKEN)) ||
             (false == configJsonData[AFM_CONFIG_SYS_STATUS_TOKEN].isArray()))
        {
            qWarning() << "Invalid System Status Notification List data";
            break;
        }

        QJsonArray sysStatusNotifyListJson = configJsonData[AFM_CONFIG_SYS_STATUS_TOKEN].toArray();
        QStringList sysStatusNotifyList = parseSystemStatusConfigData(sysStatusNotifyListJson);
        if (true == sysStatusNotifyList.isEmpty())
        {
            qWarning() << "Failed to Parse & Validate System Status Notification Config Data";
            break;
        }

        qDebug() << "Valid System Status Notification List = " << sysStatusNotifyList;

        /* Parse Status Info of System Status Notification for which Pre-Integrated OTT App has to Exit */
        m_exitOnSysStatus = parseExitOnSystemStatusConfigData(sysStatusNotifyList,
                                                              configJsonData);
        if (true == m_exitOnSysStatus.isEmpty())
        {
            qWarning() << "Failed to Parse Exit System Status Config Data";
            break;
        }

        qDebug() << "Valid Exit System Status List Count " << m_exitOnSysStatus.count();

        /* Validate & Parse SuspendOnBootup Section */
        /* Apps to be Suspended On Bootup is optional. Ignore if not available */
        if ((false == configJsonData.contains(AFM_CONFIG_SUSPEND_APPS_ON_BOOTUP_TOKEN)) ||
             (false == configJsonData[AFM_CONFIG_SUSPEND_APPS_ON_BOOTUP_TOKEN].isArray()))
        {
            qWarning() << "Invalid SuspendOnBootup data";
        }
        else
        {
            QJsonArray suspendOnBootupAppsArrayJson = configJsonData[AFM_CONFIG_SUSPEND_APPS_ON_BOOTUP_TOKEN].toArray();
            QList<int> validSuspendOnBootupApps = parseSuspendOnBootupApps(suspendOnBootupAppsArrayJson);
            if (true == validSuspendOnBootupApps.isEmpty())
            {
                qWarning() << "No OTT App has to be suspended on bootup.";
            }
            else
            {
                m_supendOnBootUpApps = validSuspendOnBootupApps;
            }

            qDebug() << "List of Valid OTT Apps to be Suspended on Bootup = " << m_supendOnBootUpApps;
        }

        /* Validate & Parse OTTApps Section */
        if ((false == configJsonData.contains(AFM_CONFIG_OTT_XAPPS_TOKEN)) ||
             (false == configJsonData[AFM_CONFIG_OTT_XAPPS_TOKEN].isArray()))
        {
            qWarning() << "Invalid OTT Apps data";
            break;
        }

        QJsonArray ottAppsArrayJson = configJsonData[AFM_CONFIG_OTT_XAPPS_TOKEN].toArray();

        ottXApps = parseApps(ottAppsArrayJson);
        if (true == ottXApps.isEmpty())
        {
            qWarning() << "No Pre-Integrated OTT App configured";
            break;
        }

        qDebug() << "List of Valid Pre-Integrated OTT Apps = " << ottXApps;
        m_xApps.insert(AFM_APP_TYPE_PREINT_OTT_APP, ottXApps);

        /* Validate & Parse Sys Apps Section */
        /* System Apps is optional. Ignore if not available */
        if ((false == configJsonData.contains(AFM_CONFIG_SYS_XAPPS_TOKEN)) ||
             (false == configJsonData[AFM_CONFIG_SYS_XAPPS_TOKEN].isArray()))
        {
            qWarning() << "Invalid Pre-Integrated Sys Apps data";
        }
        else
        {

            QJsonArray sysAppsArrayJson = configJsonData[AFM_CONFIG_SYS_XAPPS_TOKEN].toArray();
            sysXApps = parseApps(sysAppsArrayJson);
            qDebug() << "List of Valid Pre-Integrated Sys Apps = " << sysXApps;
            m_xApps.insert(AFM_APP_TYPE_PREINT_SYS_APP, sysXApps);
        }

#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
        /* Check if Sys Apps are parsed properly */
        /* As this is optional field, return error if required */
        if (true == sysXApps.isEmpty())
        {
            qWarning() << "No Pre-Integrated Sys App configured";
            break;
        }
#endif
        /* Validate & Parse App provision Support */
        /* App Provision support is optional. Ignore if not available */

        if ((false == configJsonData.contains(AFM_CONFIG_APP_PROVISION_SUPPORT)) ||
             (false == configJsonData[AFM_CONFIG_APP_PROVISION_SUPPORT].isBool()))
        {
            qWarning() << "Invalid App provision Config data";
        }
        else
        {
            m_isAppProvisionSupported = configJsonData[AFM_CONFIG_APP_PROVISION_SUPPORT].toBool();
            qInfo() << "App Provision Supported :" << m_isAppProvisionSupported;
        }

#ifdef ENABLE_AVS
        /* Validate and parse voice controller configurations */
        if (false == configJsonData.contains(AFM_CONFIG_VOICE_CONTROLLER_NOTIFICATION_TOKEN))
        {
            qWarning() << "AVS Feature is enabled, but no voice controller related configurations defined ";
        }
        else
        {
            QJsonArray vcConfigJsonArray  = configJsonData[AFM_CONFIG_VOICE_CONTROLLER_NOTIFICATION_TOKEN].toArray();
            m_vcConfigJsonArray = parseVCNotificationConfig(vcConfigJsonArray);

            if (m_vcConfigJsonArray.isEmpty() == true)
            {
                qWarning() << "AVS Feature is enabled but no valid VC Config is defined";
            }
        }
#endif
        /* On Success, update return status */
        retStatus = AFM_STATUS_SUCCESS;
    } while (0);
    return retStatus;
}


/**
 * @brief readAndParseUserKeyMapConfigData - Reads and parses User KeyMap Config Data,
 *        which provides HDI to CDI Key Mapping for given platform.
 * @param None.
 * @return Returns List of Key Info on Success & Empty List on failure.
 */
QMap<uint32_t, uint32_t> AFMConfiguration::readAndParseUserKeyMapConfigData()
{
    eAFM_Status status = AFM_STATUS_FAILED; //Return Status of Called API
    QMap<uint32_t, uint32_t> usrKeyMapList = QMap<uint32_t, uint32_t> (); //Return User KeyMap Key List

    QString keyConfigFileName = AFM_KEY_CONFIG_FILE_PATH;
    keyConfigFileName.append(AFM_KEY_CONFIG_FILE_NAME);

    qTrace() << "Read User KeyMap Config File:" << keyConfigFileName;

    /* Read Data from User Key Config File */
    QString keyConfigFileContent = readFile(keyConfigFileName);
    if (true == keyConfigFileContent.isEmpty())
    {
        qWarning() << "Failed to read from file:" << keyConfigFileName;
    }
    else
    {
        qInfo() << "Successfully read from file:" << keyConfigFileName;

        QTextStream keyConfigTxtStream(&keyConfigFileContent);

        /* Check if file is Empty */
        if (true == keyConfigTxtStream.atEnd())
        {
            qWarning() << "Empty file:" << keyConfigFileName;
        }
        else
        {
            /* Read the File and get data line by line */
            while (false == keyConfigTxtStream.atEnd())
            {
                QString configLine = keyConfigTxtStream.readLine();
                configLine.remove(QChar(' '), Qt::CaseInsensitive); //Remove whitespaces

                /* If the line read is an Empty Line then Skip */
                if (true == configLine.isEmpty())
                {
                    qTrace() << "Skipping Empty Line";
                }
                /* If the line read is an Comment then Skip */
                else if ((true == configLine.startsWith("#")) ||
                         (true == configLine.startsWith("/")))
                {
                    qTrace() << "Skipping Comment Line" << configLine;
                }
                /* If a Valid HDI KEY Token is found, parse it */
                else if ((true == configLine.startsWith(AFM_HDI_IR_KEY_TOKEN)) ||
                         (true == configLine.startsWith(AFM_HDI_FP_KEY_TOKEN)))
                {
                    qInfo() << "HDI CDI key Mapping Found >> " << configLine;
                    QStringList hdiCdiMapping = configLine.split('=', QString::SkipEmptyParts);
                    QString hdiKeyString = QString();
                    QString cdiKeyString = QString();

                    foreach (const QString &mappingString, hdiCdiMapping)
                    {
                        if ((true == mappingString.startsWith(AFM_HDI_IR_KEY_TOKEN)) ||
                            (true == mappingString.startsWith(AFM_HDI_FP_KEY_TOKEN)))
                        {
                            hdiKeyString = mappingString;
                        }
                        else if (true == mappingString.startsWith(AFM_CDI_KEY_TOKEN))
                        {
                            cdiKeyString = mappingString;
                        }
                    }

                    /* If both HDI & CDI Key names are valid, then finding respective Key Ids */
                    if ((false == hdiKeyString.isEmpty()) && (false == cdiKeyString.isEmpty()))
                    {
                        uint32_t cdiKeyId = 0;  //CDI key Id
                        uint32_t hdiKeyId = 0;  //HDI key Id

                        /* Get HDI Key Id from the Mapping Table */
                        status = getMatchingHDIKeyId(hdiKeyString, &hdiKeyId);
                        if (AFM_STATUS_SUCCESS == status)
                        {
                            /* Get CDI Key Id from the Mapping Table */
                            status = getMatchingCDIKeyId(cdiKeyString, &cdiKeyId);
                            if (AFM_STATUS_SUCCESS == status)
                            {
                                usrKeyMapList.insert(hdiKeyId, cdiKeyId);
                                qInfo() << "hdiKey " << hdiKeyString << ":"
                                        << hex << hdiKeyId
                                        << " <> cdiKey " << cdiKeyString << ":"
                                        << hex << cdiKeyId;
                            }
                            else
                            {
                                qWarning() << cdiKeyString << " Invalid CDI Key Name";
                            }
                        }
                        else
                        {
                            qWarning() << hdiKeyString << " Invalid HDI Key Name";
                        }
                    }
                }
                else
                {
                    qTrace() << "Skipping Other Lines >>" << configLine;
                }
            }

            /* Check If Keys are Parsed Successfully */
            if (true == usrKeyMapList.isEmpty())
            {
                qInfo() << "No User Key Map Config Found";
            }
        }

    }

    return usrKeyMapList;
}


/**
 * @brief parseSystemStatusConfigData - Parses Master System Status List data.
 * @param sysStatusArrayJson - System Status list Config Data in JsonArray Format.
 * @return Returns List of Valid System Status on Success &
 *                 Empty QStringList on Failure.
 */
QStringList AFMConfiguration::parseSystemStatusConfigData(QJsonArray sysStatusArrayJson)
{
    QStringList validSystemStatusList = QStringList();   //List of valid System Status
    uint32_t validSysStatusCount = 0; //Counter for Valid System Status
    eAFM_Status status = AFM_STATUS_FAILED; //Status of Called API's
    int validSysStatusNotifyId = AFM_MAX_NOTIFICATION_ID; //Id of Valid System Status Notification.
    bool isParsingFailed = false; //Flag to check if parsing has failed
    SettingsAndSystemStatusUtils settingNSysStatusUtil = SettingsAndSystemStatusUtils(); //System Status Util

    do
    {
        /* Check if System Status Notification Array is Empty */
        if (true == sysStatusArrayJson.isEmpty())
        {
            qWarning() << "System Status Notification List is empty";
            break;
        }

        /* Check if each System Status Notification is valid */
        foreach (const QJsonValue &sysStatusJson, sysStatusArrayJson)
        {
            /* Check if each System Status Notification is String */
            if (true == sysStatusJson.isString())
            {
                /* Parse Each System Status */
                QString systemStatus = sysStatusJson.toString();

                /* Check if System Status Name is Valid */
                status = settingNSysStatusUtil.getMatchingSysStatusNotifyId(systemStatus,
                                                                            validSysStatusNotifyId);
                if ((AFM_STATUS_SUCCESS == status) &&
                    (AFM_MAX_NOTIFICATION_ID != validSysStatusNotifyId))
                {
                    qInfo() << systemStatus << " is a valid System Status Notification";
                    validSystemStatusList.append(systemStatus);
                    validSysStatusCount++;
                }
                else
                {
                    qWarning() << systemStatus << " is an inValid System Status Notification";
                    isParsingFailed = true;
                    break;
                }
            }
            else
            {
                qWarning() << "inValid System Status:" << sysStatusJson;
                isParsingFailed = true;
                break;
            }
        }

        /* Clear the list if parsing has failed */
        if (true == isParsingFailed)
        {
            validSystemStatusList.clear();
            break;
        }

        /* Removes duplicates, if any */
        if (0 < validSysStatusCount)
        {
            qDebug() << validSysStatusCount << " Valid System Status Found";

            int duplicates = validSystemStatusList.removeDuplicates();
            if (0 < duplicates)
            {
                qTrace() << "Successfully removed " << duplicates << " Duplicates.";
            }
        }

    } while(0);

    return validSystemStatusList;
}


/**
 * @brief parseExitOnSystemStatusConfigData - Parses System Status Info for each of the System
 *        Status sent along with associated action & stores exit System Status Info in the list.
 * @param sysStatusList - List os System Status for which Configuration data has to be parsed.
 * @param configJsonData - Config Data in Json Format.
 * @return Returns Map of Id of System Status with Exit System Status Info Parsed & Validated on Success &
 *                 Empty QMap on failure.
 */
QMap<int, QString> AFMConfiguration::parseExitOnSystemStatusConfigData(QStringList sysStatusList,
                                                                       QJsonObject configJsonData)
{
    QMap<int, QString> exitOnSysStatusList = QMap<int, QString>(); //Return Variable of this API
    eAFM_Status status = AFM_STATUS_FAILED; //Status of Called API's
    bool isParsingFailed = false; //Flag to check if parsing has failed
    SettingsAndSystemStatusUtils settingNSysStatusUtil = SettingsAndSystemStatusUtils(); //System Status Util

    do
    {
        /* Check if System Status List is Empty */
        if (true == sysStatusList.isEmpty())
        {
            qWarning() << "System Status Notification List is empty";
            break;
        }

        qInfo() << "List of System Status for which Exit List has to be parsed is "
                << sysStatusList;

        /* Check if Json Configuration data is valid */
        if (true == configJsonData.isEmpty())
        {
            qWarning() << "Invalid System Status Exit Config data";
            break;
        }

        /* Now parse Exit System Status List for each of the System Status */
        foreach (const QString &sysStatus, sysStatusList)
        {
            /* Id of Valid System Status Notification. */
            int validSysStatusNotifyId = AFM_MAX_NOTIFICATION_ID;

            /* Check if System Status Name is Valid */
            status = settingNSysStatusUtil.getMatchingSysStatusNotifyId(sysStatus,
                                                                        validSysStatusNotifyId);
            if ((AFM_STATUS_SUCCESS != status) ||
                (AFM_MAX_NOTIFICATION_ID == validSysStatusNotifyId))
            {
                qWarning() << sysStatus << " is an inValid System Status Notification";
                isParsingFailed = true;
                break;
            }

            qInfo() << sysStatus << " is a valid System Status Notification";

            /* Check if System Status Exit Config Info is available */
            if ((false == configJsonData.contains(sysStatus)) ||
                (false == configJsonData[sysStatus].isArray()))
            {
                qWarning() << "System Status Exit Config Info not available for System Status:"
                           << sysStatus;
                isParsingFailed = true;
                break;
            }

            QJsonArray sysStatusInfoArray = configJsonData[sysStatus].toArray();

            /* Parse System Status Info Configuration */
            foreach (const QJsonValue &sysStatusInfoJsonVal, sysStatusInfoArray)
            {
                if (false == sysStatusInfoJsonVal.isObject())
                {
                    qWarning() << "Invalid System Status Info Json Value:"
                               << sysStatusInfoJsonVal;
                    break;
                }

                QJsonObject sysStatusInfoJsonObj = sysStatusInfoJsonVal.toObject();

                if ((false == sysStatusInfoJsonObj.contains(AFM_CONFIG_SYS_STATUS_INFO_TOKEN)) ||
                    (false == sysStatusInfoJsonObj[AFM_CONFIG_SYS_STATUS_INFO_TOKEN].isString()))
                {
                    qWarning() << "Invalid System Status Info:" << sysStatusInfoJsonObj;
                    isParsingFailed = true;
                    break;
                }

                QString sysStatusInfo = sysStatusInfoJsonObj[AFM_CONFIG_SYS_STATUS_INFO_TOKEN].toString();

                if ((false == sysStatusInfoJsonObj.contains(AFM_CONFIG_SYS_STATUS_ACTION_TOKEN)) ||
                    (false == sysStatusInfoJsonObj[AFM_CONFIG_SYS_STATUS_ACTION_TOKEN].isString()))
                {
                    qWarning() << "Invalid System Status Info Action:" << sysStatusInfoJsonObj;
                    isParsingFailed = true;
                    break;
                }

                QString sysStatusAction = sysStatusInfoJsonObj[AFM_CONFIG_SYS_STATUS_ACTION_TOKEN].toString();

                /* Validate System Status Notification Action and Store it if it is Exit */
                if (0 == QString::compare(sysStatusAction,
                                          AFM_SYSTEM_STATUS_ACTION_EXIT, Qt::CaseSensitive))
                {
                    exitOnSysStatusList.insertMulti(validSysStatusNotifyId, sysStatusInfo);
                    qInfo() << "Valid Exit StatusInfo:" << sysStatusInfo
                            << " for SysStatusId:" << validSysStatusNotifyId;
                }
                else if (0 == QString::compare(sysStatusAction,
                                               AFM_SYSTEM_STATUS_ACTION_IGNORE, Qt::CaseSensitive))
                {
                    qInfo() << "Valid Ignore StatusInfo:" << sysStatusInfo
                            << " for SysStatusId:" << validSysStatusNotifyId;
                }
                else
                {
                    qInfo() << "InValid StatusInfo:" << sysStatusInfo
                            << " for SysStatusId:" << validSysStatusNotifyId;
                    isParsingFailed = true;
                    break;
                }
            }

            /* Dont proceed further if parsing has failed */
            if (true == isParsingFailed)
            {
                break;
            }
        }

        /* Clear the list if parsing has failed */
        if (true == isParsingFailed)
        {
            exitOnSysStatusList.clear();
            break;
        }

    } while (0);

    return exitOnSysStatusList;
}


/**
 * @brief parseSuspendOnBootupApps - Parses List of OTT Apps to be suspended on bootup
 *        and stores in the list.
 * @param suspendOnBootupAppsArrayJson - Apps List to be suspended on bootup in JsonArray Format.
 * @return Returns List of Apps to be suspended on bootup on Success &
 *                 Empty List on failure or if no apps needs to be suspended.
 */
QList<int> AFMConfiguration::parseSuspendOnBootupApps(QJsonArray suspendOnBootupAppsArrayJson)
{
    QList<int> validSuspendOnBootupApps = QList<int>();   //List of valid Apps to be suspended on Bootup
    validSuspendOnBootupApps = parseAppList(suspendOnBootupAppsArrayJson);
    return validSuspendOnBootupApps;
}


/**
 * @brief parseApps - Parses List of Apps supported and stores in the list.
 * @param appsArrayJson - Apps List supported in JsonArray Format.
 * @return Returns List of Apps supported on Success &
 *                 Empty List on failure.
 */
QList<int> AFMConfiguration::parseApps(QJsonArray appsArrayJson)
{
    QList<int> validApps = QList<int>();   //List of valid Apps supported
    validApps = parseAppList(appsArrayJson);
    return validApps;
}


/**
 * @brief parseAppList - Parses App List.
 * @param appListArrayJson - Apps List in JsonArray Format.
 * @return Returns App List on Success & Empty List on failure.
 */
QList<int> AFMConfiguration::parseAppList(QJsonArray appListArrayJson)
{
    QList<int> validAppList = QList<int>();   //List of valid Apps supported
    uint32_t validAppsCount = 0; //Counter for Valid Apps

    qTrace() << "Apps List Array Json = " << appListArrayJson;

    do
    {
        /* Check if Apps List Json is Empty */
        if(true == appListArrayJson.isEmpty())
        {
            qWarning() << "Apps List is empty";
            break;
        }

        /* Check if each App Name is valid */
        foreach(const QJsonValue &appJson, appListArrayJson)
        {
            /* Check if each App Name is String */
            if(true == appJson.isString())
            {
                QString appName = appJson.toString();
                qTrace() << "App Name:" << appJson;

                /* Check if each App Name is Valid */
                int appId = getMatchingAppId(appName);
                if (AFM_APP_ID_INVALID != appId)
                {
                    /* Check for duplicates, before inserting */
                    if (false == validAppList.contains(appId))
                    {
                        validAppList.append(appId);
                        qDebug() << "Valid App:" << appName << " with Id:" << appId;
                        validAppsCount++;
                    }
                    else
                    {
                        qDebug() << "Duplicate Entry for App:" << appName << " with Id:" << appId;
                    }
                }
            }
            else
            {
                qTrace() << "inValid App:" << appJson;
            }
        }
    } while(0);

    return validAppList;
}

/**
 * @brief parseKeyActionMapConfigData - Parses Key/Action Info.
 * @param configJsonData - Config Data in Json Format.
 * @return Returns Returns KeyAction List on Success & Empty List on failure.
 */
QMap<int, QString> AFMConfiguration::parseKeyActionMapConfigData(QJsonObject configJsonData)
{
    QMap<int, QString>  keyActionList = QMap<int, QString>(); //Return Variable of this API
    uint32_t            keyIdx = 0; // Index for Key List
    uint32_t            hdiKeyId = 0;  //HDI key Id
    tAFM_KeyActionMap   defaultKeyActionList[] = AFM_KEY_ACTION_MAP;
    uint32_t            numOfKeyActions = sizeof(defaultKeyActionList)/sizeof(defaultKeyActionList[0]);
    QString             actionArray[] = AFM_ACTION_LIST;
    bool                isParsingFailed = false; //Flag to check if parsing has failed
    bool                isValidAction = false;

    if ((false == configJsonData.contains(AFM_CONFIG_KEY_ACTION_TOKEN)) ||
         (false == configJsonData[AFM_CONFIG_KEY_ACTION_TOKEN].isArray()))
    {
        qDebug() << "KeyAction map not passed, so using default. numOfKeyActions: " << numOfKeyActions;
        for (keyIdx = 0; keyIdx < numOfKeyActions; keyIdx++)
        {
            keyActionList.insert(defaultKeyActionList[keyIdx].m_keyHDIValue,
                    defaultKeyActionList[keyIdx].m_keyAction);
        }
    }
    else
    {
        QJsonArray keyActionListJson = configJsonData[AFM_CONFIG_KEY_ACTION_TOKEN].toArray();
        do
        {
            /* Check if System Status Notification Array is Empty */
            if (true == keyActionListJson.isEmpty())
            {
                qWarning() << "Key Action list is empty";
                break;
            }

            /* Check if each System Status Notification is valid */
            foreach (const QJsonValue &keyActionJson, keyActionListJson)
            {
                if (false == keyActionJson.isObject())
                {
                    qWarning() << "Invalid KeyAction Json Value:" << keyActionJson;
                    break;
                }

                QJsonObject keyActionJsonObject = keyActionJson.toObject();

                if ((false == keyActionJsonObject.contains(AFM_CONFIG_KEY_ACTION_MAP_KEY_TOKEN)) ||
                    (false == keyActionJsonObject[AFM_CONFIG_KEY_ACTION_MAP_KEY_TOKEN].isString()))
                {
                    qWarning() << "Invalid KeyAction token: Key:" << keyActionJsonObject;
                    isParsingFailed = true;
                    break;
                }

                QString hdikeyString = keyActionJsonObject[AFM_CONFIG_KEY_ACTION_MAP_KEY_TOKEN].toString();

                /* Get HDI Key Id from the Mapping Table */
                if (AFM_STATUS_SUCCESS == getMatchingHDIKeyId(hdikeyString, &hdiKeyId))
                {
                    if ((false == keyActionJsonObject.contains(AFM_CONFIG_KEY_ACTION_MAP_ACTION_TOKEN)) ||
                        (false == keyActionJsonObject[AFM_CONFIG_KEY_ACTION_MAP_ACTION_TOKEN].isString()))
                    {
                        qWarning() << "Invalid KeyAction token: Action:" << keyActionJsonObject;
                        isParsingFailed = true;
                        break;
                    }

                    isValidAction = false;
                    QString action = keyActionJsonObject[AFM_CONFIG_KEY_ACTION_MAP_ACTION_TOKEN].toString();

                    /* validate action */
                    for (keyIdx = 0; keyIdx < sizeof(actionArray)/sizeof(actionArray[0]); keyIdx ++)
                    {
                        if (0 == QString::compare(action, actionArray[keyIdx], Qt::CaseSensitive))
                        {
                            isValidAction = true;
                            break;
                        }
                    }

                    /* add to the list if valid action specified */
                    if (true == isValidAction)
                    {
                        keyActionList.insert(hdiKeyId, action);
                    }
                    else
                    {
                        qWarning() << "parseKeyActionMapConfigData: invalid action: " << action;
                        isParsingFailed = true;
                        break;
                    }
                }
                else
                {
                    qWarning() << "Invalid HDI key specified: hdikeyString: " << hdikeyString;
                    isParsingFailed = true;
                    break;
                }
            }
            /* Clear the list if parsing has failed */
            if (true == isParsingFailed)
            {
                qWarning() << "Parsing failed so clearing key list";
                keyActionList.clear();
                break;
            }
        } while (0);
    }
    return keyActionList;
}
} // namespace cmaf_appframeworkmgr
