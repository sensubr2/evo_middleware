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


#ifndef __SETTINGSANDSYSTEMSTATUSUTILS_H__
#define __SETTINGSANDSYSTEMSTATUSUTILS_H__

/*
 *=================================
 * SettingsAndSystemStatusUtils.h
 *=================================
 * This module provides provides Settings and System Status Utility functions
 * to be used across Application Framework Manager Interfaces/Modules.
 */


#include <QObject>
#include "AFMDefs.h"


/*
 **************************************************************************
 * List of common Enums
 **************************************************************************
 */

/*
 **************************************************************************
 * List of common Macros
 **************************************************************************
 */

/**
 * @brief AFM_SYSTEM_STATUS_INFO_DELIMITER, defines Delimiter for System Status Info.
 */
#define AFM_SYSTEM_STATUS_INFO_DELIMITER                    ":"

#define AFM_SMART_CARD_EX_MAX_LENGTH                        12

/**
 * @brief AFM_CA_STATUS_EXIT_ACTION_MAP, defines Mapper between CA System Status Info
 *        & Exit Action Value.
 */
#define AFM_CA_STATUS_EXIT_ACTION_MAP                                    \
    {                                                                    \
        { "CA_CODE:1",                  "CARD_REMOVED"              },   \
        { "CA_CODE:2",                  "CARD_REMOVED"              },   \
        { "CA_CODE:6",                  "OVER_AIR_MSG"              },   \
        { "CA_CODE:11",                 "CARD_REMOVED"              },   \
        { "CA_CODE:14",                 "OVER_AIR_MSG"              },   \
        { "CA_CODE:16",                 "OVER_AIR_MSG"              },   \
        { "CA_CODE:22",                 "OVER_AIR_MSG"              },   \
        { "CA_CODE:25",                 "CARD_REMOVED"              }    \
    };

/**
 * @brief AFM_DEV_THERMAL_STATUS_EXIT_ACTION_MAP, defines Mapper between Device Thermal Status Info
 *        & Exit Action Value.
 */
#define AFM_DEV_THERMAL_STATUS_EXIT_ACTION_MAP                           \
    {                                                                    \
        { "HDD:ON",               "HDD_POWER_STATE_CHANGE"          },   \
        { "HDD:OFF",              "HDD_POWER_STATE_CHANGE"          },   \
        { "HDD:SHUTDOWN",         "HDD_POWER_STATE_CHANGE"          },   \
        { "CPU:ON",               "THERMAL_STATE_CHANGE"            },   \
        { "CPU:OFF",              "THERMAL_STATE_CHANGE"            },   \
        { "CPU:SHUTDOWN",         "THERMAL_STATE_CHANGE"            }    \
    };

/**
 * @brief AFM_AUTOSTANDBY_STATUS_EXIT_ACTION_MAP, defines Mapper between AutoStandby Status Info
 *        & Exit Action Value.
 */
#define AFM_AUTOSTANDBY_STATUS_EXIT_ACTION_MAP                           \
    {                                                                    \
        { "DISPLAY_WARNING",            "AUTO_STANDBY_WARNING"      },   \
        { "REMOVE_WARNING",             "AUTO_STANDBY_WARNING"      },   \
        { "SWITCH_TO_STANDBY",          "AUTO_STANDBY_REQUEST"      }    \
    };

/**
 * @brief AFM_REMINDER_STATUS_EXIT_ACTION_MAP, defines Mapper between Reminder Info
 *        & Exit Action Value. type:1=reminder, type:2=auto tune.
 */
#define AFM_REMINDER_STATUS_EXIT_ACTION_MAP                              \
    {                                                                    \
        { "REMINDER_TYPE:1",            "REMINDER"                  },   \
        { "REMINDER_TYPE:2",            "REMINDER_AUTO_TUNE"        }    \
    };

/**
 * @brief AFM_CA_SYSTEM_STATUS_EXIT_ACTION_MAP, defines Mapper between CA System Info
 *        & Exit Action Value.
 */
#define AFM_CA_SYSTEM_STATUS_EXIT_ACTION_MAP                                            \
    {                                                                                   \
        { "smartCardAuthFlag:false",            "ACCOUNT_SUSPENDED"                 },  \
        { "smartCardPairedFlag:false",          "CARD_NOT_PAIRED"                   },  \
        { "isCommercial:true",                  "EXIT_ON_COMMERICIAL_MODE"          },  \
        { "isPartialDisconnect:true",           "EXIT_ON_PARTIAL_DISCONNECT_MODE"   }   \
    };


/**
 * @brief AFM_CUSTOMER_INFO_EXIT_ACTION_MAP, defines Mapper between Customer Info
 *        & Exit Action Value.
 */
#define AFM_CUSTOMER_INFO_EXIT_ACTION_MAP                                \
    {                                                                    \
        { "rtnStatus:new",              "CUSTOMER_INFO_NEW"         },   \
        { "rtnStatus:changed",          "CUSTOMER_INFO_CHANGED"     },   \
        { "rtnStatus:existing",         "CUSTOMER_INFO_EXISTING"    }    \
    };

/**
 * @brief AFM_PREFIX_FOR_REMINDER_TYPE, defines Prefix for reminder type configuration.
 */
#define AFM_PREFIX_FOR_REMINDER_TYPE                "REMINDER_TYPE"


/**
 * @brief AFM_COUNTRY_CODE_SETTING_VALUE_LIST, defines List of supported Country Code Setting Values.
 *        This Country Code List is defined as per ISO 3-digit code from ISO 3166-alpha-3.
 */
#define AFM_COUNTRY_CODE_SETTING_VALUE_LIST                              \
    {                                                                    \
        "ARE",                                                           \
        "AUS",                                                           \
        "BHR",                                                           \
        "CAN",                                                           \
        "CHN",                                                           \
        "DEU",                                                           \
        "DNK",                                                           \
        "EGY",                                                           \
        "ESP",                                                           \
        "FRA",                                                           \
        "GBR",                                                           \
        "GRC",                                                           \
        "HKG",                                                           \
        "HRV",                                                           \
        "HUN",                                                           \
        "IDN",                                                           \
        "IND",                                                           \
        "IRL",                                                           \
        "ISR",                                                           \
        "ITA",                                                           \
        "JPN",                                                           \
        "KAZ",                                                           \
        "KOR",                                                           \
        "KWT",                                                           \
        "MEX",                                                           \
        "MMR",                                                           \
        "MYS",                                                           \
        "NLD",                                                           \
        "NOR",                                                           \
        "NZL",                                                           \
        "PHL",                                                           \
        "POL",                                                           \
        "PRT",                                                           \
        "QAT",                                                           \
        "ROU",                                                           \
        "RUS",                                                           \
        "SAU",                                                           \
        "SGP",                                                           \
        "SRB",                                                           \
        "SVN",                                                           \
        "THA",                                                           \
        "TUR",                                                           \
        "TWN",                                                           \
        "UKR",                                                           \
        "USA",                                                           \
        "ZAF"                                                            \
    };

/**
 * @brief AFM_LANG_CODE_SETTING_VALUE_LIST, defines List of supported Language Code Setting Values.
 *        This Language Code List is defined as per ISO 3-digit code from ISO 639-2 Standard.
 *        This list is added with languages supported by middleware.
 */
#define AFM_LANG_CODE_SETTING_VALUE_LIST                                 \
    {                                                                    \
        "ara",                                                           \
        "ben",                                                           \
        "bos",                                                           \
        "bul",                                                           \
        "bur",                                                           \
        "cat",                                                           \
        "chi",                                                           \
        "deu",                                                           \
        "eng",                                                           \
        "fra",                                                           \
        "fre",                                                           \
        "glg",                                                           \
        "goh",                                                           \
        "grc",                                                           \
        "gre",                                                           \
        "heb",                                                           \
        "hin",                                                           \
        "hrv",                                                           \
        "hun",                                                           \
        "ind",                                                           \
        "jpn",                                                           \
        "kan",                                                           \
        "kaz",                                                           \
        "kor",                                                           \
        "mac",                                                           \
        "mal",                                                           \
        "mar",                                                           \
        "may",                                                           \
        "mis",                                                           \
        "nor",                                                           \
        "pan",                                                           \
        "pol",                                                           \
        "por",                                                           \
        "rum",                                                           \
        "rus",                                                           \
        "slv",                                                           \
        "spa",                                                           \
        "srp",                                                           \
        "tam",                                                           \
        "tel",                                                           \
        "tgl",                                                           \
        "tha",                                                           \
        "tur",                                                           \
        "ukr",                                                           \
        "urd",                                                           \
        "zho",                                                           \
    };

/**
 * @brief AFM_NW_TYPE_SETTING_VALUE_LIST, defines List of supported Network Type Setting Values.
 */
#define AFM_NW_TYPE_SETTING_VALUE_LIST                                   \
    {                                                                    \
       XAPP_NETWORK_TYPE_VALUE_ETHERNET,                                 \
       XAPP_NETWORK_TYPE_VALUE_WIFI                                      \
    };

/**
 * @brief AFM_HDMIAUDIOPREF_SETTING_VALUE_LIST, defines List of supported HDMI Audio Preference
 *        Setting Values.
 */
#define AFM_HDMIAUDIOPREF_SETTING_VALUE_LIST                             \
    {                                                                    \
       XAPP_HDMIAUDIOPREF_TYPE_VALUE_PCM,                                \
       XAPP_HDMIAUDIOPREF_TYPE_VALUE_DOLBY,                              \
       XAPP_HDMIAUDIOPREF_TYPE_VALUE_DOLBYPLUS,                          \
       XAPP_HDMIAUDIOPREF_TYPE_VALUE_AUTO                                \
    };

/**
 * @brief AFM_SPDIFAUDIOPREF_SETTING_VALUE_LIST, defines List of supported SPDIF Audio Preference
 *        Setting Values.
 */
#define AFM_SPDIFAUDIOPREF_SETTING_VALUE_LIST                            \
    {                                                                    \
       XAPP_SPDIFPREF_TYPE_VALUE_PCM,                                    \
       XAPP_SPDIFPREF_TYPE_VALUE_DOLBY                                   \
    };

/**
 * @brief AFM_DISPLAYRESOLUTION_SETTING_VALUE_LIST, defines List of supported Display Resolution
 *        Setting Values.
 */
#define AFM_DISPLAYRESOLUTION_SETTING_VALUE_LIST                         \
    {                                                                    \
       XAPP_DISPLAYRESOLUTION_TYPE_640x480P,                             \
       XAPP_DISPLAYRESOLUTION_TYPE_720x480I,                             \
       XAPP_DISPLAYRESOLUTION_TYPE_720x480P,                             \
       XAPP_DISPLAYRESOLUTION_TYPE_720x576I,                             \
       XAPP_DISPLAYRESOLUTION_TYPE_720x576P,                             \
       XAPP_DISPLAYRESOLUTION_TYPE_1280x720P,                            \
       XAPP_DISPLAYRESOLUTION_TYPE_1920x1080I,                           \
       XAPP_DISPLAYRESOLUTION_TYPE_1920x1080P,                           \
       XAPP_DISPLAYRESOLUTION_TYPE_3840x2160P,                           \
       XAPP_DISPLAYRESOLUTION_TYPE_AUTO                                  \
    };

/**
 * @brief AFM_VIDEOREFRESH_RATE_SETTING_VALUE_LIST, defines List of supported Video Refresh Rate
 *        Setting Values.
 */
#define AFM_VIDEOREFRESH_RATE_SETTING_VALUE_LIST                        \
    {                                                                   \
       XAPP_VIDEOREFRESH_RATE_25HZ,                                     \
       XAPP_VIDEOREFRESH_RATE_50HZ,                                     \
       XAPP_VIDEOREFRESH_RATE_60HZ,                                     \
       XAPP_VIDEOREFRESH_RATE_30HZ,                                     \
       XAPP_VIDEOREFRESH_RATE_29_97HZ,                                  \
       XAPP_VIDEOREFRESH_RATE_59_94HZ,                                  \
       XAPP_VIDEOREFRESH_RATE_24HZ,                                     \
       XAPP_VIDEOREFRESH_RATE_23_976HZ,                                 \
       XAPP_VIDEOREFRESH_RATE_AUTO                                      \
    };

/**
 * @brief AFM_MUTE_STATE_SETTING_VALUE_LIST, defines List of supported Mute State Setting Values.
 */
#define AFM_MUTE_STATE_SETTING_VALUE_LIST                                \
    {                                                                    \
       XAPP_MUTESTATE_TYPE_VALUE_OFF,                                    \
       XAPP_MUTESTATE_TYPE_VALUE_ON                                      \
    };

/**
 * @brief AFM_PREFIX_FOR_SETTINGS_VALUE_IN_HEX, defines Prefix for System Setting Value in Hexadecimal.
 */
#define AFM_PREFIX_FOR_SETTINGS_VALUE_IN_HEX                "0x"


/*
 **************************************************************************
 * List of common Structures
 **************************************************************************
 */

    /**
     * @brief tAFM_SysStatusExitActionMap, defines Structure that maps
     *        System Status Info with Exit Action.
     */
    typedef struct _AFM_SysStatusExitActionMap {
       QString      m_sysStatusInfo;
       QString      m_sysStatusExitAction;
    } tAFM_SysStatusExitActionMap;


namespace cmaf_appframeworkmgr
{
/**
 * @brief SettingsAndSystemStatusUtils, provides Settings and System Status Utility
 *        functions to be used across Application Framework Manager Interfaces/Modules.
 */

class SettingsAndSystemStatusUtils : public QObject {
Q_OBJECT

public:
    SettingsAndSystemStatusUtils();
    SettingsAndSystemStatusUtils(const SettingsAndSystemStatusUtils& other);
    ~SettingsAndSystemStatusUtils();

    /**
     * @brief getMatchingSysStatusNotifyId - Gets Matching Id of the System Status Notification,
     *                                       if the given System Status Notification Name is valid.
     * @param sysStatusNotifyName - Name of the System Status Notification.
     * @param sysStatusNotifyId - On Success Id of the given System Status Notification.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status getMatchingSysStatusNotifyId(const QString sysStatusNotifyName,
                                             int &sysStatusNotifyId);

    /**
     * @brief formSysStatusInfo - Forms System Status Info String for the given CA Status.
     * @param caStatusInfo - CA Status Info Notification.
     * @return Returns CA System Status Info on Success & Empty String on failure.
     */
    QStringList formSysStatusInfo(const tAFM_CAStatusInfo caStatusInfo);

    /**
     * @brief formSysStatusInfo - Forms System Status Info String for the given AutoStandby Status.
     * @param autoStandbyInfo - AutoStandby Status Info Notification.
     * @return Returns AutoStandby System Status Info on Success & Empty String on failure.
     */
    QStringList formSysStatusInfo(const tAFM_AutoStandbyInfo autoStandbyInfo);

    /**
     * @brief formSysStatusInfo - Forms System Status Info String for the given Device Thermal Status.
     * @param devThermalStateInfo - Device Thermal Status Info Notification.
     * @return Returns Device Thermal Status Info on Success & Empty String on failure.
     */
    QStringList formSysStatusInfo(const tAFM_DevThermalStateInfo devThermalStateInfo);

    /**
     * @brief formSysStatusInfo - Forms System Status Info String for the given reminder event.
     * @param reminderInfo - reminder event info details Notification.
     * @return Returns Reminder Event Info on Success & Empty String on failure.
     */
    QStringList formSysStatusInfo(const tAFM_ReminderInfo reminderInfo);

    /**
     * @brief formSysStatusInfo - Forms System Status Info String for the given CA System Info.
     * @param caSystemStatusInfo - CA System Status Info Notification.
     * @return Returns CA System Status Info on Success & Empty String on failure.
     */
    QStringList formSysStatusInfo(const tAFM_CASysStatusInfo &caSystemStatusInfo);

    /**
     * @brief formSysStatusInfo - Forms System Status Info String for the Customer Info.
     * @param customerInfo - Customer Info.
     * @return Returns Customer Info on Success & Empty String on failure.
     */
    QStringList formSysStatusInfo(const tAFM_CustomerInfo customerInfo);

    /**
     * @brief isValidSysStatusExitCriteria - Checks whether given System Status is a valid Exit Criteria.
     * @param sysStatusNotifyId - Id of System Status Notification.
     * @param sysStatusInfo - System Status Info.
     * @param exitOnSysStatusList - List of Exit Criteria for System Status Notification.
     * @return Returns true on Success & false on failure.
     */
    bool isValidSysStatusExitCriteria(eAFM_SysStatusNotifyId sysStatusNotifyId,
                                      QString sysStatusInfo,
                                      QMap <int, QString> exitOnSysStatusList);

    /**
     * @brief getMatchingSysStatusExitAction - Returns Matching System Status Exit Action.
     * @param exitSysStatusInfo - Info of System Status that caused exit of OTT Application.
     * @return Returns Matching System Status Exit Action on Success & Empty String on failure.
     */
    QString getMatchingSysStatusExitAction(tAFM_SystemStatusInfo exitSysStatusInfo);

    /**
     * @brief isValidSettingName - Checks if Setting Name is valid.
     * @param settingName - Name of the App Setting.
     * @return Returns true if Setting Name is valid & false otherwise.
     */
    bool isValidSettingName(const QString settingName);

    /**
     * @brief isValidSysSettingValue - Checks whether the Setting Value is valid for the given Setting.
     * @param sysSettingName - Name of System Setting.
     * @param sysSettingValue - Value of the System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidSysSettingValue(const QString sysSettingName, const QString sysSettingValue);

private:

    /**
     * @brief getMatchingCAStatusExitAction - Returns Matching CA Status Exit Action.
     * @param sysStatusInfo - Info of CA Status that caused exit of OTT Application.
     * @return Returns Matching CA Status Exit Action on Success & Empty String on failure.
     */
    QString getMatchingCAStatusExitAction(QString sysStatusInfo);

    /**
     * @brief getMatchingAutoStdbyStatusExitAction - Returns Matching AutoStandby Status Exit Action.
     * @param sysStatusInfo - Info of AutoStandby Status that caused exit of OTT Application.
     * @return Returns Matching AutoStandby Status Exit Action on Success & Empty String on failure.
     */
    QString getMatchingAutoStdbyStatusExitAction(QString sysStatusInfo);

    /**
     * @brief getMatchingDevThermalStatusExitAction - Returns Matching Device Thermal Status Exit Action.
     * @param sysStatusInfo - Info of Device Thermal Status that caused exit of OTT Application.
     * @return Returns Matching Device Thermal Status Exit Action on Success & Empty String on failure.
     */
    QString getMatchingDevThermalStatusExitAction(QString sysStatusInfo);

    /**
     * @brief getMatchingReminderNotifyExitAction - Returns Matching Reminder Status Exit Action.
     * @param sysStatusInfo - Info of reminder event Status that caused exit of OTT Application.
     * @return Returns Matching reminder notification Exit Action on Success & Empty String on failure.
     */
    QString getMatchingReminderNotifyExitAction(QString sysStatusInfo);

    /**
     * @brief getMatchingCASysStatusExitAction - Returns Matching CA System Status Exit Action.
     * @param sysStatusInfo - Info of ca system status event Status that caused exit of OTT Application.
     * @return Returns Matching CA System Status Exit Action on Success & Empty String on failure.
     */
    QString getMatchingCASysStatusExitAction(QString sysStatusInfo);

    /**
     * @brief getMatchingCustomerInfoExitAction - Returns Matching Customer Info Exit Action.
     * @param sysStatusInfo - Change of customer info that caused exit of OTT Application.
     * @return Returns Matching Customer info Exit Action on Success & Empty String on failure.
     */
    QString getMatchingCustomerInfoExitAction(QString sysStatusInfo);

    /**
     * @brief isValidCountryCodeValue - Checks whether the Setting Value is valid Country Code Value.
     * @param countryCodeValue - Value of the Country Code System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidCountryCodeValue(const QString countryCodeValue);

    /**
     * @brief isValidLangCodeValue - Checks whether the Setting Value is valid Language Code Value.
     * @param langCodeValue - Value of the Language Code System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidLangCodeValue(const QString langCodeValue);

    /**
     * @brief isValidNwTypeValue - Checks whether the Setting Value is valid Network Type Value.
     * @param nwTypeValue - Value of the Network Type System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidNwTypeValue(const QString nwTypeValue);

    /**
     * @brief isValidHdmiAudioPrefValue - Checks whether the Setting Value is valid Hdmi Audio Pref Value.
     * @param hdmiAudioPrefValue - Value of the HDMI Audio Preference System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidHdmiAudioPrefValue(const QString hdmiAudioPrefValue);

    /**
     * @brief isValidSpdifAudioPrefValue - Checks whether the Setting Value is valid SPDIF Audio Pref Value.
     * @param spdifAudioPrefValue - Value of the SPDIF Audio Preference System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidSpdifAudioPrefValue(const QString spdifAudioPrefValue);

    /**
     * @brief isValidDispResolutionValue - Checks whether the Setting Value is valid Display Resolution Value.
     * @param dispResolutionValue - Value of the Display Resolution System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidDispResolutionValue(const QString dispResolutionValue);

    /**
     * @brief isValidVideoRefreshRateValue - Checks whether the Setting Value is valid Video Refresh Rate Value.
     * @param videoRefreshRateValue - Value of the Video Refresh Rate System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidVideoRefreshRateValue(const QString videoRefreshRateValue);

    /**
     * @brief isValidVolumeLevelValue - Checks whether the Setting Value is valid Volume Level Value.
     * @param volumeLevelValue - Value of the Volume Level System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidVolumeLevelValue(const QString volumeLevelValue);

    /**
     * @brief isValidMuteStateValue - Checks whether the Setting Value is valid Mute State Value.
     * @param muteStateValue - Value of the Mute State System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidMuteStateValue(const QString muteStateValue);

    /**
     * @brief isValidAudioDelayValue - Checks whether the Setting Value is valid audio delay Value.
     * @param audioDelayValue - Value of the audio delay System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidAudioDelayValue(const QString audioDelayValue);

    /**
     * @brief isValidStbIdentity - Checks whether the Setting Value is valid bca id Value.
     * @param bcaValue - Value of the bca System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidStbIdentity(const QString bcaValue);

    /**
     * @brief isValidSmartCard - Checks whether the Setting Value is valid smartCardNumber Value.
     * @param smartCardValue - Value of the smartCardNumber System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidSmartCard(const QString smartCardValue);

    /**
     * @brief isValidFriendlyName - Checks whether the Setting Value is valid friendly Name Value.
     * @param friendlyNameValue - Value of the friendly Name System Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isValidFriendlyName(const QString friendlyNameValue);

    /**
     * @brief isValidSoftwareVersion - Checks whether the Setting Value is Valid Software Version Value.
     * @param softwareVersionValue - Value of the Software Version System Setting.
     * @return Returns true on Success & false on Failure.
     */
    bool isValidSoftwareVersion(const QString softwareVersionValue);

    /**
     * @brief isValidSmartCardEx - Checks whether the Setting Value is valid smartCardNumber Value.
     * @param smartCardValue - Value of the smartCardNumber System Setting.This contain 12 digit smart card number
     *                         whereas the isValidSmartCard validates for 10 digit smart card number
     * @return Returns true on Success & false on failure.
     */
    bool isValidSmartCardEx(const QString smartCardValue);

    /**
     * @brief isValidHouseholdId - Checks whether the Setting Value is Valid Household Value.
     * @param householdIdValue - Value of the Household ID.
     * @return Returns true on Success & false on Failure.
     */
    bool isValidHouseholdId(const QString householdIdValue);

    /**
     * @brief isValidCAStbId - Checks whether the Setting Value is valid CA STB ID.
     * @param caStbIdValue - Value of the CA STB ID.
     * @return Returns true on Success & false on Failure.
     */
    bool isValidCAStbId(const QString caStbIdValue);

    /**
     * @brief isValidStbSerialNumber - Checks whether the Setting Value is Valid STB serial number
     * @param stbSerialNumberValue - Value of the STB serial number.
     * @return Returns true on Success & false on Failure.
     */
    bool isValidStbSerialNumber(const QString stbSerialNumberValue);

};

}

#endif /* __SETTINGSANDSYSTEMSTATUSUTILS_H__ */
