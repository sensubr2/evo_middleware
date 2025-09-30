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
 *==================================
 * SettingsAndSystemStatusUtils.cpp
 *==================================
 * This module provides provides Settings and System Status Utility functions
 * to be used across Application Framework Manager Interfaces/Modules.
 */

#include <QDebug>
#include "cmaflogger.h"
#include "SettingsAndSystemStatusJSONFields.h"
#include "SettingsAndSystemStatusUtils.h"
#include "safe_lib.h"



namespace cmaf_appframeworkmgr
{

/*
 **************************************************************************
 * List of Static Variables
 **************************************************************************
 */

/**
 * @brief gAllSettings - Contains Full List of System Settings.
 */
static const tAFM_SettingMap    gAllSettings[] = AFM_SETTINGS_ID_MAP;

/**
 * @brief gNumOfSettings - Contains Number of System Settings in the Full Settings List.
 */
static const uint32_t           gNumOfSettings = sizeof(gAllSettings)/sizeof(gAllSettings[0]);

/*
 **************************************************************************
 * Public Function Definitions
 **************************************************************************
 */


SettingsAndSystemStatusUtils::SettingsAndSystemStatusUtils()
{
}


SettingsAndSystemStatusUtils::SettingsAndSystemStatusUtils(const SettingsAndSystemStatusUtils& other):
      QObject(other.parent())
{
}


SettingsAndSystemStatusUtils::~SettingsAndSystemStatusUtils()
{
}


/**
 * @brief getMatchingSysStatusNotifyId - Gets Matching Id of the System Status Notification,
 *                                       if the given System Status Notification Name is valid.
 * @param sysStatusNotifyName - Name of the System Status Notification.
 * @param sysStatusNotifyId - On Success Id of the given System Status Notification.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status SettingsAndSystemStatusUtils::getMatchingSysStatusNotifyId(const QString sysStatusNotifyName,
                                                                       int &sysStatusNotifyId)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Value of the API
    uint32_t systemStatusNameIdx = 0; //Index for System Status Names
    uint32_t systemStatusNamesCnt = 0; // No of System Status in the System Status list
    tAFM_SysStatusNotifyIdMap allSystemStatus[] = AFM_SYSTEM_STATUS_NOTIFY_ID_MAP; // Full System Status Notifications list

    qTrace() << "System Status Notification Name:" << sysStatusNotifyName;

    systemStatusNamesCnt = sizeof(allSystemStatus)/sizeof(allSystemStatus[0]);
    qDebug() << "No of System Status Notifications:" << systemStatusNamesCnt;

    /* Validate Input Parameters */
    if (true != sysStatusNotifyName.isEmpty())
    {
        /* Check if System Status is valid */
        for (systemStatusNameIdx = 0; systemStatusNameIdx < systemStatusNamesCnt;
             systemStatusNameIdx++)
        {
            if(0 == QString::compare(sysStatusNotifyName,
                                     allSystemStatus[systemStatusNameIdx].m_sysStatusName,
                                     Qt::CaseSensitive))
            {
                qDebug() << "Valid System Status Name:" << sysStatusNotifyName;
                sysStatusNotifyId = allSystemStatus[systemStatusNameIdx].m_sysStatusNotifyId;
                retStatus = AFM_STATUS_SUCCESS;
                break;
            }
        }

        /* Check if Valid System Status is Found */
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            sysStatusNotifyId = AFM_MAX_NOTIFICATION_ID;
            qWarning() << sysStatusNotifyName << " is not a Valid System Status Name";
        }
    }
    else
    {
        qWarning() << "Empty System Status Notification Name";
    }

    return retStatus;
}


/**
 * @brief formSysStatusInfo - Forms System Status Info String for the given CA Status.
 * @param caStatusInfo - CA Status Info Notification.
 * @return Returns CA System Status Info on Success & Empty String on failure.
 */
QStringList SettingsAndSystemStatusUtils::formSysStatusInfo(const tAFM_CAStatusInfo caStatusInfo)
{
    QString sysStatusInfo = QString();
    QStringList sysStatusInfoList = QStringList(); // Return Value of this API

    /* For CA System Status, the System Status is formed using caStatusType & caId Fields */
    sysStatusInfo.append(caStatusInfo.m_caStatusType);
    sysStatusInfo.append(AFM_SYSTEM_STATUS_INFO_DELIMITER);
    sysStatusInfo.append(QString::number(caStatusInfo.m_caId));
    sysStatusInfoList.append(sysStatusInfo);
    qInfo() << "CA Status Info:" << sysStatusInfo;

    return sysStatusInfoList;
}


/**
 * @brief formSysStatusInfo - Forms System Status Info String for the given AutoStandby Status.
 * @param autoStandbyInfo - AutoStandby Status Info Notification.
 * @return Returns AutoStandby System Status Info on Success & Empty String on failure.
 */
QStringList SettingsAndSystemStatusUtils::formSysStatusInfo(const tAFM_AutoStandbyInfo autoStandbyInfo)
{
    QString sysStatusInfo = QString();
    QStringList sysStatusInfoList = QStringList(); // Return Value of this API

    /* For AutoStandby System Status, the System Status is formed using Auto Standby Prefix
       & m_autoStdbyStatus Fields */
    sysStatusInfo.append(autoStandbyInfo.m_autoStdbyStatus);
    sysStatusInfoList.append(sysStatusInfo);

    qInfo() << "AutoStandby Status Info:" << sysStatusInfo;

    return sysStatusInfoList;
}


/**
 * @brief formSysStatusInfo - Forms System Status Info String for the given Device Thermal Status.
 * @param devThermalStateInfo - Device Thermal Status Info Notification.
 * @return Returns Device Thermal Status Info on Success & Empty String on failure.
 */
QStringList SettingsAndSystemStatusUtils::formSysStatusInfo(const tAFM_DevThermalStateInfo devThermalStateInfo)
{
    QString sysStatusInfo = QString();
    QStringList sysStatusInfoList = QStringList(); // Return Value of this API

    /* For Device Thermal System Status, the System Status is formed using m_devType
       & m_warnType Fields */
    sysStatusInfo.append(devThermalStateInfo.m_devType);
    sysStatusInfo.append(AFM_SYSTEM_STATUS_INFO_DELIMITER);
    sysStatusInfo.append(devThermalStateInfo.m_warnType);
    sysStatusInfoList.append(sysStatusInfo);

    qInfo() << "Device Thermal Status Info:" << sysStatusInfo;

    return sysStatusInfoList;
}


/**
 * @brief formSysStatusInfo - Forms System Status Info String for the given reminder event.
 * @param reminderInfo - reminder event info details Notification.
 * @return Returns Reminder Event Info on Success & Empty String on failure.
 */
QStringList SettingsAndSystemStatusUtils::formSysStatusInfo(const tAFM_ReminderInfo reminderInfo)
{
    QString sysStatusInfo = QString();
    QStringList sysStatusInfoList = QStringList(); // Return Value of this API

    /* For Reminder Event, the System Status is formed using m_reminderType
       & m_reminderContentId Fields */
    sysStatusInfo.append(AFM_PREFIX_FOR_REMINDER_TYPE);
    sysStatusInfo.append(AFM_SYSTEM_STATUS_INFO_DELIMITER);
    sysStatusInfo.append(QString::number(reminderInfo.m_reminderType));
    sysStatusInfoList.append(sysStatusInfo);

    qInfo() << "Reminder Event Details:" << sysStatusInfo;

    return sysStatusInfoList;
}


/**
 * @brief formSysStatusInfo - Forms System Status Info String for the given CA System Status.
 * @param caSystemStatusInfo - CA System Status Info Notification.
 * @return Returns CA System Status Info on Success & Empty String on failure.
 */
QStringList SettingsAndSystemStatusUtils::formSysStatusInfo(const tAFM_CASysStatusInfo &caSystemStatusInfo)
{
    QString sysStatusInfo = QString();
    errno_t safeCStatus = EOK;
    int difference = -1;
    QStringList sysStatusInfoList = QStringList(); // Return Value of this API
    int personalBitIndex = 0;

    //TODO - PVR_AUTHORIZATION_MODIFIED will be handled later
    /* For CA System Status, the System Status is formed using m_isCardAuthorised or m_isCommercialBitSet field */

    safeCStatus = strncmp_s(caSystemStatusInfo.m_caSysStatusEvent,
                            AFM_MAX_CA_SYS_STATUS_EVENT_SIZE,
                            AFM_CA_CARD_CONFIG_MODIFIED_EVENT_TYPE,
                            strnlen_s(AFM_CA_CARD_CONFIG_MODIFIED_EVENT_TYPE, AFM_MAX_CA_SYS_STATUS_EVENT_SIZE),
                            &difference);
    if ((safeCStatus == EOK) && (difference == 0))
    {
        /* Form Smart Card Authorization Info */
        sysStatusInfo.append(AFM_CA_SYSTEM_JSON_CARD_AUTHORISATION_STATUS);
        sysStatusInfo.append(AFM_SYSTEM_STATUS_INFO_DELIMITER);
        sysStatusInfo.append(QVariant(caSystemStatusInfo.m_CASysStatusSpecificInfo.m_cardConfigInfo.m_isCardAuthorised).toString());
        sysStatusInfoList.append(sysStatusInfo);

        /* Form Smart Card Pairing Info */
        sysStatusInfo = QString(AFM_CA_SYSTEM_JSON_CARD_PAIRING_STATUS);
        sysStatusInfo.append(AFM_SYSTEM_STATUS_INFO_DELIMITER);
        sysStatusInfo.append(QVariant(caSystemStatusInfo.m_CASysStatusSpecificInfo.m_cardConfigInfo.m_isCardPaired).toString());
        sysStatusInfoList.append(sysStatusInfo);
    }
    else
    {
        safeCStatus = strncmp_s(caSystemStatusInfo.m_caSysStatusEvent,
                                AFM_MAX_CA_SYS_STATUS_EVENT_SIZE,
                                AFM_CA_PERSONAL_BIT_MODIFIED_EVENT_TYPE,
                                strnlen_s(AFM_CA_PERSONAL_BIT_MODIFIED_EVENT_TYPE, AFM_MAX_CA_SYS_STATUS_EVENT_SIZE),
                                &difference);
        if ((safeCStatus == EOK) && (difference == 0))
        {
            for ( personalBitIndex = 0 ; personalBitIndex < AFM_PERSONAL_BITS_MAX ; personalBitIndex++)
            {
                if (caSystemStatusInfo.m_CASysStatusSpecificInfo.m_personalBitsInfo.m_isPersonalBitUpdated[personalBitIndex] == true)
                {
                    sysStatusInfo.clear();
                    sysStatusInfo.append(caSystemStatusInfo.m_CASysStatusSpecificInfo.m_personalBitsInfo.m_personalBitString[personalBitIndex]);
                    sysStatusInfo.append(AFM_SYSTEM_STATUS_INFO_DELIMITER);
                    sysStatusInfo.append(QVariant(caSystemStatusInfo.m_CASysStatusSpecificInfo.m_personalBitsInfo.m_personalBitValue[personalBitIndex]).toString());
                    sysStatusInfoList.append(sysStatusInfo);
                }
            }
        }
        else
        {
            /*******************************************************************
               If further personal bits added,should be handled here
            *******************************************************************/
            qWarning() << "formSysStatusInfo - Failed to form sys staus info : safec failure or notified sys status not valid";
        }
    }

    qInfo() << "CA Status Info:" << sysStatusInfo;

    return sysStatusInfoList;
}

/**
 * @brief formSysStatusInfo - Forms System Status Info String for the given customer info change.
 * @param customerInfo - Customer info details Notification.
 * @return Returns Customer Info on Success & Empty String on failure.
 */
QStringList SettingsAndSystemStatusUtils::formSysStatusInfo(const tAFM_CustomerInfo customerInfo)
{
    QString sysStatusInfo = QString();
    QStringList sysStatusInfoList = QStringList(); // Return Value of this API

    /* For Customer Info, the System Status is formed using m_rtnStatus Field */
    sysStatusInfo.append(AFM_CUSTOMER_INFO_JSON_RTN_STATUS);
    sysStatusInfo.append(AFM_SYSTEM_STATUS_INFO_DELIMITER);
    sysStatusInfo.append(customerInfo.m_rtnStatus);
    sysStatusInfoList.append(sysStatusInfo);

    qInfo() << "Customer Info Details:" << sysStatusInfo;

    return sysStatusInfoList;
}

/**
 * @brief isValidSysStatusExitCriteria - Checks whether given System Status is a valid Exit Criteria.
 * @param sysStatusNotifyId - Id of System Status Notification.
 * @param sysStatusInfo - System Status Info.
 * @param exitOnSysStatusList - List of Exit Criteria for System Status Notification.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidSysStatusExitCriteria(eAFM_SysStatusNotifyId sysStatusNotifyId,
                                                                QString sysStatusInfo,
                                                                QMap <int, QString> exitOnSysStatusList)
{
    bool isExitCriteria = false; //Return Status of this API

    qInfo() << "Id of System Status Notification:" << sysStatusNotifyId
            << " & System Status Info:" << sysStatusInfo;

    /* Get the List of Exit Status Info List for the given System Status Id */
    QList <QString> exitStatusInfoList = exitOnSysStatusList.values(sysStatusNotifyId);

    if (true == exitStatusInfoList.isEmpty())
    {
        qInfo() << "System Status Exit Criteria is Empty.";
    }
    /* Check if the received System Status Info is Part of Exit Criteria */
    else if (false == exitStatusInfoList.contains(sysStatusInfo))
    {
        qInfo() << "System Status Info:" << sysStatusInfo
                << " is not a Exit Criteria for System Status with Id:" << sysStatusNotifyId;
    }
    else
    {
        isExitCriteria = true;
        qInfo() << "System Status Info:" << sysStatusInfo
                << " is a valid Exit Criteria for System Status with Id:" << sysStatusNotifyId;
    }

    return isExitCriteria;
}


/**
 * @brief isValidSettingName - Checks if Setting Name is valid.
 * @param settingName - Name of the App Setting.
 * @return Returns true if Setting Name is valid & false otherwise.
 */
bool SettingsAndSystemStatusUtils::isValidSettingName(const QString settingName)
{
    bool isValidSetting = false; //Flag Indicates if Setting Name is valid
    uint32_t settingsIdx = 0; //Index for Settings

    qDebug() << "Name of System Setting " << settingName;

    /* Check if each Setting is Valid */
    for (settingsIdx = 0; settingsIdx < gNumOfSettings; settingsIdx++)
    {
        if(0 == QString::compare(settingName,
                                 gAllSettings[settingsIdx].m_settingName,
                                 Qt::CaseSensitive))
        {
            qDebug() << "Valid Setting:" << settingName;
            isValidSetting = true;
            break;
        }
    }
    return isValidSetting;
}


/**
 * @brief isValidSysSettingValue - Checks whether the Setting Value is valid for the given Setting.
 * @param sysSettingName - Name of System Setting.
 * @param sysSettingValue - Value of the System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidSysSettingValue(const QString sysSettingName,
                                                          const QString sysSettingValue)
{
    bool validSettingValueFlag = false; //Return Status of this API

    qInfo() << "Name of System Setting:" << sysSettingName
            << " & System Setting Value:" << sysSettingValue;

    if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_COUNTRYCODE, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidCountryCodeValue(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_LANGUAGECODE, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidLangCodeValue(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_NETWORKTYPE, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidNwTypeValue(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_HDMIAUDIOPREF, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidHdmiAudioPrefValue(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_SPDIFPREF, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidSpdifAudioPrefValue(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_DISPLAYRESOLUTION, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidDispResolutionValue(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_VIDEO_REFRESH_RATE, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidVideoRefreshRateValue(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_VOLUMELEVEL, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidVolumeLevelValue(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_MUTESTATE, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidMuteStateValue(sysSettingValue);
    }
    else if ((0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_HDMI_DELAY, Qt::CaseSensitive)) ||
             (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_SPDIF_DELAY, Qt::CaseSensitive)))
    {
        validSettingValueFlag = isValidAudioDelayValue(sysSettingValue);
    }
    else if ((0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_MANUFACTURER_ID, Qt::CaseSensitive)) ||
             (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_MODEL_ID, Qt::CaseSensitive)) ||
             (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_HARDWARE_ID, Qt::CaseSensitive)))
    {
        validSettingValueFlag = isValidStbIdentity(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_SMARTCARD_NUMBER, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidSmartCard(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_SMARTCARD_NUMBER_EX, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidSmartCardEx(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_FRIENDLY, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidFriendlyName(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_SOFTWARE_VERSION, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidSoftwareVersion(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_HOUSEHOLD_ID, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidHouseholdId(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_DEVICE_ID, Qt::CaseSensitive))
    {
        /*For validation same function as CA_STB_ID can be used*/
        validSettingValueFlag = isValidCAStbId(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_DEVICE_SERIAL_NUMBER, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidStbSerialNumber(sysSettingValue);
    }
    else if (0 == QString::compare(sysSettingName, XAPP_SETTINGS_NAME_CA_STB_ID, Qt::CaseSensitive))
    {
        validSettingValueFlag = isValidCAStbId(sysSettingValue);
    }
    else
    {
        qDebug() << "Invalid Setting Name:" << sysSettingName;
    }

    if (true == validSettingValueFlag)
    {
        qInfo() << "Valid Setting Value:" << sysSettingValue;
    }
    else
    {
        qInfo() << "Invalid Setting Value:" << sysSettingValue;
    }

    return validSettingValueFlag;
}


/**
 * @brief getMatchingSysStatusExitAction - Returns Matching System Status Exit Action.
 * @param exitSysStatusInfo - Info of System Status that caused exit of OTT Application.
 * @return Returns Matching System Status Exit Action on Success & Empty String on failure.
 */
QString SettingsAndSystemStatusUtils::getMatchingSysStatusExitAction(tAFM_SystemStatusInfo exitSysStatusInfo)
{
    QString sysStatusExitAction = QString(); //Return Status of this API
    int sysStatusNotifyId = exitSysStatusInfo.m_sysStatusNotifyId;
    QString sysStatusInfo = exitSysStatusInfo.m_sysStatusInfo;

    qInfo() << "Id of System Status Notification:" << sysStatusNotifyId
            << " & System Status Info:" << sysStatusInfo;

    /* Get Matching Exit action based on the System Status Notification Id */
    switch(sysStatusNotifyId)
    {
        /* Currently for below System Status Notification, there is no requirement to Exit OTT Apps */
        /* So Ignoring below System Status Notifications */
        case AFM_PRESENTATION_NOTIFICATION_ID:
        case AFM_BROADCASTDATA_NOTIFICATION_ID:
        case AFM_TDT_NOTIFICATION_ID:
        case AFM_TOT_NOTIFICATION_ID:
        case AFM_RECORD_NOTIFICATION_ID:
        case AFM_DEV_INFO_NOTIFICATION_ID:
        case AFM_PING_NOTIFICATION_ID:
        case AFM_CONFLICT_NOTIFICATION_ID:
        case AFM_INTERACTIVE_NOTIFICATION_ID:
        case AFM_MGW_NOTIFICATION_ID:
        case AFM_WIFI_NOTIFICATION_ID:
        case AFM_NETWORK_NOTIFICATION_ID:
        case AFM_NWM_NOTIFICATION_ID:
        case AFM_BLUETOOTH_NOTIFICATION_ID:
        case AFM_SIGNAL_QUALITY_NOTIFICATION_ID:
        case AFM_SIGNAL_STATUS_NOTIFICATION_ID:
        case AFM_MGW_SYS_STATE_NOTIFICATION_ID:
        case AFM_SYS_STATE_NOTIFICATION_ID:
        case AFM_DEVICE_CONNECTION_STATUS_NOTIFICATION_ID:
        case AFM_DISK_STATUS_NOTIFICATION_ID:
        {
            qInfo() << "Ignoring the System Status Notification with Id:"
                    << sysStatusNotifyId;
        }
        break;

        case AFM_CA_STATUS_NOTIFICATION_ID:
        {
            /* Update CA Exit Action */
            sysStatusExitAction = getMatchingCAStatusExitAction(sysStatusInfo);

            qInfo() << "CA Exit Action Formed is " << sysStatusExitAction;
        }
        break;

        case AFM_AUTOSTANDBY_NOTIFICATION_ID:
        {
            /* Update AutoStandby Exit Action */
            sysStatusExitAction = getMatchingAutoStdbyStatusExitAction(sysStatusInfo);

            qInfo() << "AutoStandby Exit Action Formed is " << sysStatusExitAction;
        }
        break;

        case AFM_DEV_THERMAL_STATE_NOTIFICATION_ID:
        {
            /* Update Device Thermal Exit Action */
            sysStatusExitAction = getMatchingDevThermalStatusExitAction(sysStatusInfo);

            qInfo() << "Device Thermal Exit Action Formed is " << sysStatusExitAction;
        }
        break;

        case AFM_REMINDER_NOTIFICATION_ID:
        {
            /* Update Reminder Event Exit Action */
            sysStatusExitAction = getMatchingReminderNotifyExitAction(sysStatusInfo);

            qInfo() << "Reminder Notification Exit Action Formed is " << sysStatusExitAction;
        }
        break;

        case AFM_CA_SYS_STATUS_NOTIFICATION_ID:
        {
            /* Update CA System status Exit Action */
            sysStatusExitAction = getMatchingCASysStatusExitAction(sysStatusInfo);

            qInfo() << "CA System Status Exit Action Formed is " << sysStatusExitAction;
        }
        break;

        case AFM_CUSTOMER_INFO_NOTIFICATION_ID:
        {
            /* Update Customer info Exit Action */
            sysStatusExitAction = getMatchingCustomerInfoExitAction(sysStatusInfo);

            qInfo() << "Customer Info Exit Action Formed is " << sysStatusExitAction;
        }
        break;

        default:
        {
            qWarning() << "Invalid System Status Notification with Id:"
                       << sysStatusNotifyId;
        }
        break;
    }

    return sysStatusExitAction;
}


/*
 **************************************************************************
 * Private Function Definitions
 **************************************************************************
 */

/**
 * @brief getMatchingCAStatusExitAction - Returns Matching CA Status Exit Action.
 * @param sysStatusInfo - Info of CA Status that caused exit of OTT Application.
 * @return Returns Matching CA Status Exit Action on Success & Empty String on failure.
 */
QString SettingsAndSystemStatusUtils::getMatchingCAStatusExitAction(QString sysStatusInfo)
{
    QString sysStatusExitAction = QString(); //Return Status of this API
    tAFM_SysStatusExitActionMap sysStatusExitActionList[] = AFM_CA_STATUS_EXIT_ACTION_MAP;
    uint32_t numOfSysStatusExitActions = sizeof(sysStatusExitActionList)/sizeof(sysStatusExitActionList[0]);
    uint32_t sysStatusIdx = 0;

    qTrace() << "System Status Info:" << sysStatusInfo;

    /* Check if the given System Status Info is Valid */
    for (sysStatusIdx = 0; sysStatusIdx < numOfSysStatusExitActions; sysStatusIdx++)
    {
        if(0 == QString::compare(sysStatusInfo, sysStatusExitActionList[sysStatusIdx].m_sysStatusInfo,
                                 Qt::CaseSensitive))
        {
            sysStatusExitAction = sysStatusExitActionList[sysStatusIdx].m_sysStatusExitAction;
            qDebug() << "System Status Exit Action:" << sysStatusExitAction;
            break;
        }
    }

    return sysStatusExitAction;

}


/**
 * @brief getMatchingAutoStdbyStatusExitAction - Returns Matching AutoStandby Status Exit Action.
 * @param sysStatusInfo - Info of AutoStandby Status that caused exit of OTT Application.
 * @return Returns Matching AutoStandby Status Exit Action on Success & Empty String on failure.
 */
QString SettingsAndSystemStatusUtils::getMatchingAutoStdbyStatusExitAction(QString sysStatusInfo)
{
    QString sysStatusExitAction = QString(); //Return Status of this API
    tAFM_SysStatusExitActionMap sysStatusExitActionList[] = AFM_AUTOSTANDBY_STATUS_EXIT_ACTION_MAP;
    uint32_t numOfSysStatusExitActions = sizeof(sysStatusExitActionList)/sizeof(sysStatusExitActionList[0]);
    uint32_t sysStatusIdx = 0;

    qTrace() << "System Status Info:" << sysStatusInfo;

    /* Check if the given System Status Info is Valid */
    for (sysStatusIdx = 0; sysStatusIdx < numOfSysStatusExitActions; sysStatusIdx++)
    {
        if(0 == QString::compare(sysStatusInfo, sysStatusExitActionList[sysStatusIdx].m_sysStatusInfo,
                                 Qt::CaseSensitive))
        {
            sysStatusExitAction = sysStatusExitActionList[sysStatusIdx].m_sysStatusExitAction;
            qDebug() << "System Status Exit Action:" << sysStatusExitAction;
            break;
        }
    }

    return sysStatusExitAction;
}


/**
 * @brief getMatchingDevThermalStatusExitAction - Returns Matching Device Thermal Status Exit Action.
 * @param sysStatusInfo - Info of Device Thermal Status that caused exit of OTT Application.
 * @return Returns Matching Device Thermal Status Exit Action on Success & Empty String on failure.
 */
QString SettingsAndSystemStatusUtils::getMatchingDevThermalStatusExitAction(QString sysStatusInfo)
{
    QString sysStatusExitAction = QString(); //Return Status of this API
    tAFM_SysStatusExitActionMap sysStatusExitActionList[] = AFM_DEV_THERMAL_STATUS_EXIT_ACTION_MAP;
    uint32_t numOfSysStatusExitActions = sizeof(sysStatusExitActionList)/sizeof(sysStatusExitActionList[0]);
    uint32_t sysStatusIdx = 0;

    qTrace() << "System Status Info:" << sysStatusInfo;

    /* Check if the given System Status Info is Valid */
    for (sysStatusIdx = 0; sysStatusIdx < numOfSysStatusExitActions; sysStatusIdx++)
    {
        if(0 == QString::compare(sysStatusInfo, sysStatusExitActionList[sysStatusIdx].m_sysStatusInfo,
                                 Qt::CaseSensitive))
        {
            sysStatusExitAction = sysStatusExitActionList[sysStatusIdx].m_sysStatusExitAction;
            qDebug() << "System Status Exit Action:" << sysStatusExitAction;
            break;
        }
    }

    return sysStatusExitAction;
}


/**
 * @brief getMatchingReminderNotifyExitAction - Returns Matching Reminder Status Exit Action.
 * @param sysStatusInfo - Info of reminder event Status that caused exit of OTT Application.
 * @return Returns Matching reminder notification Exit Action on Success & Empty String on failure.
 */
QString SettingsAndSystemStatusUtils::getMatchingReminderNotifyExitAction(QString sysStatusInfo)
{
    QString sysStatusExitAction = QString(); //Return Status of this API
    tAFM_SysStatusExitActionMap sysStatusExitActionList[] = AFM_REMINDER_STATUS_EXIT_ACTION_MAP;
    uint32_t numOfSysStatusExitActions = sizeof(sysStatusExitActionList)/sizeof(sysStatusExitActionList[0]);
    uint32_t sysStatusIdx = 0;

    qTrace() << "System Status Info:" << sysStatusInfo;

    /* Check if the given System Status Info is Valid */
    for (sysStatusIdx = 0; sysStatusIdx < numOfSysStatusExitActions; sysStatusIdx++)
    {
        if(0 == QString::compare(sysStatusInfo, sysStatusExitActionList[sysStatusIdx].m_sysStatusInfo,
                                 Qt::CaseSensitive))
        {
            sysStatusExitAction = sysStatusExitActionList[sysStatusIdx].m_sysStatusExitAction;
            qDebug() << "System Status Exit Action:" << sysStatusExitAction;
            break;
        }
    }

    return sysStatusExitAction;
}

/**
 * @brief getMatchingCASysStatusExitAction - Returns Matching CA System Status Exit Action.
 * @param sysStatusInfo - Info of ca system status event Status that caused exit of OTT Application.
 * @return Returns Matching CA System Status Exit Action on Success & Empty String on failure.
 */
QString SettingsAndSystemStatusUtils::getMatchingCASysStatusExitAction(QString sysStatusInfo)
{
    QString sysStatusExitAction = QString(); //Return Status of this API
    tAFM_SysStatusExitActionMap sysStatusExitActionList[] = AFM_CA_SYSTEM_STATUS_EXIT_ACTION_MAP;
    uint32_t numOfSysStatusExitActions = sizeof(sysStatusExitActionList)/sizeof(sysStatusExitActionList[0]);
    uint32_t sysStatusIdx = 0;

    qTrace() << "System Status Info:" << sysStatusInfo;

    /* Check if the given System Status Info is Valid */
    for (sysStatusIdx = 0; sysStatusIdx < numOfSysStatusExitActions; sysStatusIdx++)
    {
        if(0 == QString::compare(sysStatusInfo, sysStatusExitActionList[sysStatusIdx].m_sysStatusInfo,
                                 Qt::CaseSensitive))
        {
            sysStatusExitAction = sysStatusExitActionList[sysStatusIdx].m_sysStatusExitAction;
            qDebug() << "System Status Exit Action:" << sysStatusExitAction;
            break;
        }
    }

    return sysStatusExitAction;
}

/**
 * @brief getMatchingCustomerInfoExitAction - Returns Matching Customer Info Exit Action.
 * @param sysStatusInfo - Info of Customer Info change that caused exit of OTT Application.
 * @return Returns Matching customer info changed Exit Action on Success & Empty String on failure.
 */
QString SettingsAndSystemStatusUtils::getMatchingCustomerInfoExitAction(QString sysStatusInfo)
{
    QString sysStatusExitAction = QString(); //Return Status of this API
    tAFM_SysStatusExitActionMap sysStatusExitActionList[] = AFM_CUSTOMER_INFO_EXIT_ACTION_MAP;
    uint32_t numOfSysStatusExitActions = sizeof(sysStatusExitActionList)/sizeof(sysStatusExitActionList[0]);
    uint32_t sysStatusIdx = 0;

    qTrace() << "System Status Info:" << sysStatusInfo;

    /* Check if the given System Status Info is Valid */
    for (sysStatusIdx = 0; sysStatusIdx < numOfSysStatusExitActions; sysStatusIdx++)
    {
        if(0 == QString::compare(sysStatusInfo, sysStatusExitActionList[sysStatusIdx].m_sysStatusInfo,
                                 Qt::CaseSensitive))
        {
            sysStatusExitAction = sysStatusExitActionList[sysStatusIdx].m_sysStatusExitAction;
            qDebug() << "System Status Exit Action:" << sysStatusExitAction;
            break;
        }
    }

    return sysStatusExitAction;
}

/**
 * @brief isValidCountryCodeValue - Checks whether the Setting Value is valid Country Code Value.
 * @param countryCodeValue - Value of the Country Code System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidCountryCodeValue(const QString countryCodeValue)
{
    bool isValidCountryCode = false; //Return Status of this API
    QString countryCodeList[] = AFM_COUNTRY_CODE_SETTING_VALUE_LIST; //List of Supported Country Codes
    uint32_t numOfcountryCodes = sizeof(countryCodeList)/sizeof(countryCodeList[0]); //List Size
    uint32_t countryCodeIdx = 0;

    qTrace() << "Country Code Value:" << countryCodeValue;
    qInfo() << "Num of Supported Country Code Values:" << numOfcountryCodes;

    /* Check if the given Country Code Value is Valid */
    for (countryCodeIdx = 0; countryCodeIdx < numOfcountryCodes; countryCodeIdx++)
    {
        if(0 == QString::compare(countryCodeValue, countryCodeList[countryCodeIdx],
                                 Qt::CaseSensitive))
        {
            isValidCountryCode = true;
            qInfo() << "Country Code Value is Found @ Index:" << countryCodeIdx;
            break;
        }
    }

    return isValidCountryCode;
}


/**
 * @brief isValidLangCodeValue - Checks whether the Setting Value is valid Language Code Value.
 * @param langCodeValue - Value of the Language Code System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidLangCodeValue(const QString langCodeValue)
{
    bool isValidLangCode = false; //Return Status of this API
    QString langCodeList[] = AFM_LANG_CODE_SETTING_VALUE_LIST; //List of Supported Language Codes
    uint32_t numOflangCodes = sizeof(langCodeList)/sizeof(langCodeList[0]); //List Size of Lang Codes
    uint32_t langCodeIdx = 0;

    qTrace() << "Language Code Value:" << langCodeValue;
    qInfo() << "Num of Supported Language Code Values:" << numOflangCodes;

    /* Check if the given Language Code Value is Valid */
    for (langCodeIdx = 0; langCodeIdx < numOflangCodes; langCodeIdx++)
    {
        if(0 == QString::compare(langCodeValue, langCodeList[langCodeIdx],
                                 Qt::CaseSensitive))
        {
            isValidLangCode = true;
            qInfo() << "Language Code Value is Found @ Index:" << langCodeIdx;
            break;
        }
    }

    return isValidLangCode;
}


/**
 * @brief isValidNwTypeValue - Checks whether the Setting Value is valid Network Type Value.
 * @param nwTypeValue - Value of the Network Type System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidNwTypeValue(const QString nwTypeValue)
{
    bool isValidNwType = false; //Return Status of this API
    QString nwTypeList[] = AFM_NW_TYPE_SETTING_VALUE_LIST; //List of Supported Network Types
    uint32_t numOfNwTypes = sizeof(nwTypeList)/sizeof(nwTypeList[0]); //List Size of Network Types
    uint32_t nwTypeIdx = 0;

    qTrace() << "Network Type Value:" << nwTypeValue;
    qInfo() << "Num of Supported Network Type Values:" << numOfNwTypes;

    /* Check if the given Network Type Value is Valid */
    for (nwTypeIdx = 0; nwTypeIdx < numOfNwTypes; nwTypeIdx++)
    {
        if(0 == QString::compare(nwTypeValue, nwTypeList[nwTypeIdx],
                                 Qt::CaseSensitive))
        {
            isValidNwType = true;
            qInfo() << "Network Type Value is Found @ Index:" << nwTypeIdx;
            break;
        }
    }

    return isValidNwType;
}


/**
 * @brief isValidHdmiAudioPrefValue - Checks whether the Setting Value is valid Hdmi Audio Pref Value.
 * @param hdmiAudioPrefValue - Value of the HDMI Audio Preference System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidHdmiAudioPrefValue(const QString hdmiAudioPrefValue)
{
    bool isValidHdmiAudioPref = false; //Return Status of this API
    QString hdmiAudioPrefList[] = AFM_HDMIAUDIOPREF_SETTING_VALUE_LIST; //List of Supported Hdmi Audio Pref
    uint32_t numOfHdmiAudioPrefs = sizeof(hdmiAudioPrefList)/sizeof(hdmiAudioPrefList[0]); //List Size
    uint32_t hdmiAudioPrefIdx = 0;

    qTrace() << "HDMI Audio Preference Value:" << hdmiAudioPrefValue;
    qInfo() << "Num of Supported HDMI Audio Preference Values:" << numOfHdmiAudioPrefs;

    /* Check if the given HDMI Audio Preference Value is Valid */
    for (hdmiAudioPrefIdx = 0; hdmiAudioPrefIdx < numOfHdmiAudioPrefs; hdmiAudioPrefIdx++)
    {
        if(0 == QString::compare(hdmiAudioPrefValue, hdmiAudioPrefList[hdmiAudioPrefIdx],
                                 Qt::CaseSensitive))
        {
            isValidHdmiAudioPref = true;
            qInfo() << "HDMI Audio Preference Value is Found @ Index:" << hdmiAudioPrefIdx;
            break;
        }
    }

    return isValidHdmiAudioPref;
}


/**
 * @brief isValidSpdifAudioPrefValue - Checks whether the Setting Value is valid SPDIF Audio Pref Value.
 * @param spdifAudioPrefValue - Value of the SPDIF Audio Preference System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidSpdifAudioPrefValue(const QString spdifAudioPrefValue)
{
    bool isValidSpdifAudioPref = false; //Return Status of this API
    QString spdifAudioPrefList[] = AFM_SPDIFAUDIOPREF_SETTING_VALUE_LIST; //List of Supported Hdmi Audio Pref
    uint32_t numOfSpdifAudioPrefs = sizeof(spdifAudioPrefList)/sizeof(spdifAudioPrefList[0]); //List Size
    uint32_t spdifAudioPrefIdx = 0;

    qTrace() << "SPDIF Audio Preference Value:" << spdifAudioPrefValue;
    qInfo() << "Num of Supported SPDIF Audio Preference Values:" << numOfSpdifAudioPrefs;

    /* Check if the given SPDIF Audio Preference Value is Valid */
    for (spdifAudioPrefIdx = 0; spdifAudioPrefIdx < numOfSpdifAudioPrefs; spdifAudioPrefIdx++)
    {
        if(0 == QString::compare(spdifAudioPrefValue, spdifAudioPrefList[spdifAudioPrefIdx],
                                 Qt::CaseSensitive))
        {
            isValidSpdifAudioPref = true;
            qInfo() << "SPDIF Audio Preference Value is Found @ Index:" << spdifAudioPrefIdx;
            break;
        }
    }

    return isValidSpdifAudioPref;
}


/**
 * @brief isValidDispResolutionValue - Checks whether the Setting Value is valid Display Resolution Value.
 * @param dispResolutionValue - Value of the Display Resolution System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidDispResolutionValue(const QString dispResolutionValue)
{
    bool isValidDispResolution = false; //Return Status of this API
    QString dispResolutionList[] = AFM_DISPLAYRESOLUTION_SETTING_VALUE_LIST; //List of Supported Display Resolutions
    uint32_t numOfDispResolutions = sizeof(dispResolutionList)/sizeof(dispResolutionList[0]); //List Size
    uint32_t dispResolutionIdx = 0;

    qTrace() << "Display Resolution Value:" << dispResolutionValue;
    qInfo() << "Num of Supported Display Resolution Values:" << numOfDispResolutions;

    /* Check if the given Display Resolution Value is Valid */
    for (dispResolutionIdx = 0; dispResolutionIdx < numOfDispResolutions; dispResolutionIdx++)
    {
        if(0 == QString::compare(dispResolutionValue, dispResolutionList[dispResolutionIdx],
                                 Qt::CaseSensitive))
        {
            isValidDispResolution = true;
            qInfo() << "Display Resolution Value is Found @ Index:" << dispResolutionIdx;
            break;
        }
    }

    return isValidDispResolution;
}


/**
 * @brief isValidVideoRefreshRateValue - Checks whether the Setting Value is valid Video Refresh Rate Value.
 * @param videoRefreshRateValue - Value of the Video Refresh Rate System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidVideoRefreshRateValue(const QString videoRefreshRateValue)
{
    bool isValidVideoRefreshRate = false; //Return Status of this API
    QString videoRefreshRateList[] = AFM_VIDEOREFRESH_RATE_SETTING_VALUE_LIST; //List of Supported Video Refresh Rates
    uint32_t numOfVideoRefreshRates = sizeof(videoRefreshRateList)/sizeof(videoRefreshRateList[0]); //List Size
    uint32_t videoRefreshRateIdx = 0;

    qTrace() << "Video Refresh Rate Value:" << videoRefreshRateValue;
    qInfo() << "Num of Supported Video Refresh Rate Values:" << numOfVideoRefreshRates;

    /* Check if the given Video Refresh Rate Value is Valid */
    for (videoRefreshRateIdx = 0; videoRefreshRateIdx < numOfVideoRefreshRates; videoRefreshRateIdx++)
    {
        if(0 == QString::compare(videoRefreshRateValue, videoRefreshRateList[videoRefreshRateIdx],
                                 Qt::CaseSensitive))
        {
            isValidVideoRefreshRate = true;
            qInfo() << "Video Refresh Rate Value is Found @ Index:" << videoRefreshRateIdx;
            break;
        }
    }

    return isValidVideoRefreshRate;
}


/**
 * @brief isValidVolumeLevelValue - Checks whether the Setting Value is valid Volume Level Value.
 * @param volumeLevelValue - Value of the Volume Level System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidVolumeLevelValue(const QString volumeLevelValue)
{
    bool isValidVolumeLevel = false; //Return Status of this API
    int maxVolumeLevel = 0; //Maximum Supported Volume Level
    int minVolumeLevel = 0; //Minimum Supported Volume Level
    int volumeLevel = 0; //Volume Level to be Validated
    bool isIntLevel = false; //Flag indicating whether its Integer Value

    qInfo() << "Volume Level Value:" << volumeLevelValue;

    do
    {
        /* Convert Incoming Volume Level Value in String to Number which is a Integer Value */
        volumeLevel = volumeLevelValue.toInt(&isIntLevel);
        if (false == isIntLevel)
        {
            qDebug() << "Input Volume Level is not in Integer Format" << volumeLevelValue;
            break;
        }

        /* Convert Max Volume Level Value in String to Number which is a Integer Value */
        maxVolumeLevel = QString(XAPP_VOLUME_TYPE_VALUE_MAX).toInt(&isIntLevel);
        if (false == isIntLevel)
        {
            qDebug() << "Max Volume Level is not in Integer Format" << XAPP_VOLUME_TYPE_VALUE_MAX;
            break;
        }

        /* Convert Minimum Volume Level Value in String to Number which is a Integer Value */
        minVolumeLevel = QString(XAPP_VOLUME_TYPE_VALUE_MIN).toInt(&isIntLevel);
        if (false == isIntLevel)
        {
            qDebug() << "Minimum Volume Level is not in Integer Format" << XAPP_VOLUME_TYPE_VALUE_MIN;
            break;
        }

        /* Check the incoming Volume Level is with Valid Range */
        if ((volumeLevel > maxVolumeLevel) || (volumeLevel < minVolumeLevel))
        {
            qDebug() << "Input Volume Level:" << volumeLevel << " is not in Valid Range. Min:"
                     << XAPP_VOLUME_TYPE_VALUE_MIN << " & Max:" XAPP_VOLUME_TYPE_VALUE_MAX;
            break;
        }

        isValidVolumeLevel = true;
    } while(0);

    return isValidVolumeLevel;
}


/**
 * @brief isValidMuteStateValue - Checks whether the Setting Value is valid Mute State Value.
 * @param muteStateValue - Value of the Mute State System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidMuteStateValue(const QString muteStateValue)
{
    bool isValidMuteState = false; //Return Status of this API
    QString muteStateList[] = AFM_MUTE_STATE_SETTING_VALUE_LIST; //List of Supported Mute States
    uint32_t numOfmuteStates = sizeof(muteStateList)/sizeof(muteStateList[0]); //List Size of Mute States
    uint32_t muteStateIdx = 0;

    qTrace() << "Mute State Value:" << muteStateValue;
    qInfo() << "Num of Supported Mute State Values:" << numOfmuteStates;

    /* Check if the given Mute State Value is Valid */
    for (muteStateIdx = 0; muteStateIdx < numOfmuteStates; muteStateIdx++)
    {
        if(0 == QString::compare(muteStateValue, muteStateList[muteStateIdx],
                                 Qt::CaseSensitive))
        {
            isValidMuteState = true;
            qInfo() << "Mute State Value is Found @ Index:" << muteStateIdx;
            break;
        }
    }

    return isValidMuteState;
}

/**
 * @brief isValidAudioDelayValue - Checks whether the Setting Value is valid audio delay Value.
 * @param audioDelayValue - Value of the audio delay System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidAudioDelayValue(const QString audioDelayValue)
{
    bool isValidAudioDelay = false; //Return Status of this API
    int maxAudioDelay = 0; //Maximum Supported Audio Delay
    int minAudioDelay = 0; //Minimum Supported Audio Delay
    int audioDelay = 0; //Audio Delay to be Validated
    bool isIntLevel = false; //Flag indicating whether its Integer Value

    qInfo() << "Audio Delay Value:" << audioDelayValue;

    do
    {
        /* Convert Incoming Audio Delay Value in String to Number which is a Integer Value */
        audioDelay = audioDelayValue.toInt(&isIntLevel);
        if (false == isIntLevel)
        {
            qDebug() << "Input  Audio Delay is not in Integer Format" << audioDelayValue;
            break;
        }

        /* Convert Max Audio Delay Value in String to Number which is a Integer Value */
        maxAudioDelay = QString(XAPP_AUDIODELAY_TYPE_VALUE_MAX).toInt(&isIntLevel);
        if (false == isIntLevel)
        {
            qDebug() << "Max  Audio Delay is not in Integer Format" << XAPP_AUDIODELAY_TYPE_VALUE_MAX;
            break;
        }

        /* Convert Minimum Audio Delay Value in String to Number which is a Integer Value */
        minAudioDelay = QString(XAPP_AUDIODELAY_TYPE_VALUE_MIN).toInt(&isIntLevel);
        if (false == isIntLevel)
        {
            qDebug() << "Minimum  Audio Delay is not in Integer Format" << XAPP_AUDIODELAY_TYPE_VALUE_MIN;
            break;
        }

        /* Check the incoming Audio Delay is with Valid Range */
        if ((audioDelay > maxAudioDelay) || (audioDelay < minAudioDelay))
        {
            qDebug() << "Input Audio Delay:" << audioDelay << " is not in Valid Range. Min:"
                     << XAPP_AUDIODELAY_TYPE_VALUE_MIN << " & Max:" XAPP_AUDIODELAY_TYPE_VALUE_MAX;
            break;
        }

        isValidAudioDelay = true;
    } while(0);

    return isValidAudioDelay;
}

/**
 * @brief isValidStbIdentity - Checks whether the Setting Value is valid BCA Value.
 * @param bcaValue - Value of the BCA(manufacture/model/hardware) System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidStbIdentity(const QString bcaValue)
{
    bool isValidBCA = true; //Return Status of this API
    long bcaIdValue = 0; //bca value to be Validated
    bool isIntLevel = false; //Flag indicating whether its Integer Value

    qTrace() << "BCA Value:" << bcaValue;
    qInfo() << "Since BCA values are not configurable so just need to validate with 0 ";

    bcaIdValue = bcaValue.toLong(&isIntLevel);
    if (false == isIntLevel)
    {
        qDebug() << "Input BCA value is not in Integer Format" << bcaValue;
    }
     /* Check if the given BCA Value is Valid */
    if(0 == bcaIdValue)
    {
        isValidBCA = false;
        qInfo() << "BCA Value is not fetched properly";
    }

    return isValidBCA;
}

/**
 * @brief isValidSmartCard - Checks whether the Setting Value is valid smartCardNunber Value.
 * @param smartCardValue - Value of the SmartCardNunber System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidSmartCard(const QString smartCardValue)
{
    bool isValidSmartCard = true; //Return Status of this API
    long smartCardIdValue = 0; //SmartCardNumber value to be Validated
    bool isIntLevel = false; //Flag indicating whether its Integer Value

    qTrace() << "SmartCard Value:" << smartCardValue;
    qInfo() << "Since SmartCard value is not configurable so just need to validate with 0 ";

    smartCardIdValue = smartCardValue.toLong(&isIntLevel);
    if (false == isIntLevel)
    {
        qDebug() << "Input SmartCard value is not in Integer Format" << smartCardValue;
    }
    /* Check if the given SmartCardNumber Value is Valid */
    if(0 == smartCardIdValue)
    {
        isValidSmartCard = false;
        qInfo() << "SmartCard Value is not fetched properly";
    }

    return isValidSmartCard;
}

/**
 * @brief isValidFriendlyName - Checks whether the Setting Value is valid friendly Name Value.
 * @param friendlyNameValue - Value of the friendly Name System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidFriendlyName(const QString friendlyNameValue)
{
    bool isValidFriendlyName = true; //Return Status of this API

    qTrace() << "friendlyName Value:" << friendlyNameValue;

    if (true == friendlyNameValue.isEmpty())
    {
        qDebug() << "Input friendlyName value is not valid" ;
        isValidFriendlyName = false;
    }
    else
    {
        qInfo() << "friendlyNameValue is" << friendlyNameValue;
    }
    return isValidFriendlyName;
}

/**
 * @brief isValidSoftwareVersion - Checks whether the Setting Value is Valid Software Version Value.
 * @param softwareVersionValue - Value of the Software Version System Setting.
 * @return Returns true on Success & false on Failure.
 */
bool SettingsAndSystemStatusUtils::isValidSoftwareVersion(const QString softwareVersionValue)
{
    bool isValidSoftwareVersion = true; //Return Status of this API

    qTrace() << "Software Version Value:" << softwareVersionValue;

    if (true == softwareVersionValue.isEmpty())
    {
        qDebug() << "Software Version Value is not Valid";
        isValidSoftwareVersion = false;
    }
    else
    {
        qInfo() << softwareVersionValue << " is a Valid Software Version Value.";
    }

    return isValidSoftwareVersion;
}

/**
 * @brief isValidSmartCard - Checks whether the Setting Value is valid  12 digit smartCardNunber Value.
 * @param smartCardValue - Value of the SmartCardNumber System Setting.
 * @return Returns true on Success & false on failure.
 */
bool SettingsAndSystemStatusUtils::isValidSmartCardEx(const QString smartCardValue)
{
    bool isValidSmartCard = true; //Return Status of this API
    unsigned long long smartCardIdValue = 0; //SmartCardNumber value to be Validated
    bool isIntLevel = false; //Flag indicating whether its Integer Value

    qTrace() << "SmartCardEx Value:" << smartCardValue;
    qInfo() << "Since SmartCardex value is not configurable so just need to validate with 0 ";

    /*Check if its a 12 digit smart card*/
    if(AFM_SMART_CARD_EX_MAX_LENGTH != smartCardValue.size())
    {
        isValidSmartCard = false;
        qDebug() << "Input SmartCardEx value is not having 12 digits";
    }
    smartCardIdValue = smartCardValue.toULongLong(&isIntLevel);
    if (false == isIntLevel)
    {
        qDebug() << "Input SmartCardEx value is not in Integer Format" << smartCardValue;
    }
    /* Check if the given SmartCardNumber Value is Valid */
    if(0 == smartCardIdValue)
    {
        isValidSmartCard = false;
        qInfo() << "SmartCard Value is not fetched properly";
    }

    return isValidSmartCard;
}

/**
 * @brief isValidHouseholdId - Checks whether the Setting Value is Valid Household Value.
 * @param householdIdValue - Value of the Household ID.
 * @return Returns true on Success & false on Failure.
 */
bool SettingsAndSystemStatusUtils::isValidHouseholdId(const QString householdIdValue)
{
    bool isValidHouseholdId = true;

    qTrace() << "Household id Value:" << householdIdValue;

    if (true == householdIdValue.isEmpty())
    {
        qDebug() << "Household is not Valid";
        isValidHouseholdId = false;
    }
    else
    {
        qInfo() << householdIdValue << " is a Valid Household Value.";
    }

    return isValidHouseholdId;
}

/**
 * @brief isValidCAStbId - Checks whether the Setting Value is valid CA STB ID.
 * @param caStbIdValue - Value of the CA STB ID.
 * @return Returns true on Success & false on Failure.
 */
bool SettingsAndSystemStatusUtils::isValidCAStbId(const QString caStbIdValue)
{
    bool isValidCAStbId = true; //Return Status of this API
    unsigned long long caSTBId = 0; //CaSTB ID value to be Validated
    bool isIntLevel = false; //Flag indicating whether its Integer Value

    qTrace() << "CA STB ID :" << caStbIdValue;
    qInfo() << "Since CA STB ID is not configurable so just need to validate with 0 ";

    caSTBId = caStbIdValue.toULongLong(&isIntLevel);
    if (false == isIntLevel)
    {
        qDebug() << "Input CA STB ID  is not in Integer Format" << caStbIdValue;
    }
    /* Check if the given CA STB ID Value is Valid */
    if(0 == caSTBId)
    {
        isValidCAStbId = false;
        qInfo() << "CA STB ID  is not fetched properly";
    }

    return isValidCAStbId;

}

/**
 * @brief isValidStbSerialNumber - Checks whether the Setting Value is Valid STB serial number
 * @param stbSerialNumberValue - Value of the STB serial number.
 * @return Returns true on Success & false on Failure.
 */
bool SettingsAndSystemStatusUtils::isValidStbSerialNumber(const QString stbSerialNumberValue)
{
    bool isValidStbSerialNumber = true;

    qTrace() << "STB serial number Value:" << stbSerialNumberValue;

    if (true == stbSerialNumberValue.isEmpty())
    {
        qDebug() << "STB serial number is not Valid";
        isValidStbSerialNumber = false;
    }
    else
    {
        qInfo() << stbSerialNumberValue << " is a Valid STB serial number Value.";
    }

    return isValidStbSerialNumber;

}


} // namespace cmaf_appframeworkmgr


/* SettingsAndSystemStatusUtils.cpp */
