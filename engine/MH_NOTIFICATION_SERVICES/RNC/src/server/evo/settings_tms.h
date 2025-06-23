/*
    Copyright (c) Synamedia Limited 2019


    P R O P R I E T A R Y & C O N F I D E N T I A L


    The copyright of this code and related documentation together with

    any other associated intellectual property rights are vested in

    Synamedia Limited and may not be used except in accordance with the terms

    of the licence that you have entered into with Synamedia Limited.

    Use of this material without an express license from Synamedia Limited

    shall be an infringement of copyright and any other intellectual

    property rights that may be incorporated with this material.

*/

/******************************************************************************
*  Project Name        :  EVO_CONNECT
*
*  Task/Module Name    :  RNC
*
*  File Name           :  settings_tms.h
*
*  Author Name         :  Anto Pradiph
*
*  Description         :  Interfaces to form the json data for settings and
                          notify to NSCLient
******************************************************************************/

#ifndef SETTINGS_TMS_H_
#define SETTINGS_TMS_H_

#ifdef __cplusplus
extern "C"
{
#endif

/*****************************************************************************
 Structure and Union
 ****************************************************************************/
#ifdef  ENABLE_LP64_SUPPORT
typedef void (*SETTINGS_TMS_LISTENER)(void *data, size_t length, uintptr_t user_tag);
#else
typedef void (*SETTINGS_TMS_LISTENER)(void *data, size_t length, uint32_t user_tag);
#endif

typedef struct
{
    SETTINGS_TMS_LISTENER listener;
#ifdef  ENABLE_LP64_SUPPORT
    uintptr_t            prvdata;
#else
    uint32_t            prvdata;
#endif
}SETTINGS_TMS_CONTEXT;

#define MAX_LANGUAGE_LENGTH                         (4)
#define MAX_COUNTRY_CODE_LENGTH                     (4)

#define TMS_TAG_NOTIFY_MSG_JSON_HD_SETTINGS         "hdSettings"
#define TMS_TAG_DEVICE_DISPLAY_RESOLUTION           "displayResolution"
#define TMS_TAG_VIDEO_REFRESH_RATE                  "videoRefreshRate"
#define TMS_TAG_HDMI_AUDIO_PREFERENCE               "hdmiAudioPref"
#define TMS_TAG_SPDIF_AUDIO_PREFERENCE              "spdifAudioPref"
#define TMS_TAG_BOX_LANGUAGE                        "langCode"
#define TMS_TAG_COUNTRY_CODE                        "countryCode"
#define TMS_TAG_NETWORK_TYPE                        "networkType"
#define TMS_TAG_VOLUME_LEVEL                        "volumeLevel"
#define TMS_TAG_MUTE_STATE                          "muteState"
#define TMS_TAG_HDMI_AUDIO_DELAY                    "hdmiAudioDelay"
#define TMS_TAG_SPDIF_AUDIO_DELAY                   "spdifAudioDelay"
#define TMS_TAG_MANUFACTURE_ID                      "manufacturerId"
#define TMS_TAG_MODEL_ID                            "modelId"
#define TMS_TAG_HARDWARE_ID                         "hardwareId"
#define TMS_TAG_SMARTCARD_NUMBER                    "smartCardNumber"
#define TMS_TAG_FRIENDLY_NAME                       "friendlyName"
#define TMS_TAG_SOFTWARE_VERSION                    "softwareVersion"
#define TMS_TAG_SMARTCARD_NUMBER_EX                 "smartCardNumberEx"
#define TMS_TAG_HOUSEHOLD_ID                        "householdId"
#define TMS_TAG_DEVICE_ID                           "deviceId"
#define TMS_TAG_DEVICE_SERIAL_NUMBER                "deviceSerialNumber"
#define TMS_TAG_CA_STB_ID                           "caStbId"

#define SOFTWARE_VERSION_SEPERATOR_SIZE              1
#define SOFTWARE_VERSION_SEPERATOR                   " "
#define SOFTWARE_VERSION_DELIMITOR                   "@"
#define SOFTWARE_INTERNAL_DELIMITOR                  "#"
#define VERSION_STRING_SEPERATOR_DOT                 "."
#define VERSION_STRING_SEPERATOR_UNDERSCORE          "_"
#define DATA_TYPE_UNIT_SIZE                          1
#define VERSION_STRING_NOT_AVAILABLE                 "Not_Available"
#define HOUSEHOLD_ID_STRING_NOT_AVAILABLE            "0"
/*===========================================================================*/
/**  @brief Initialize the Settings TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS SETTINGS_TMS_Init(SETTINGS_TMS_LISTENER handler, uintptr_t usertag);
#else
SYSTEM_STATUS SETTINGS_TMS_Init(SETTINGS_TMS_LISTENER handler, uint32_t usertag);
#endif
/*===========================================================================*/
/**  @brief Terminate the Settings TMS module.
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS SETTINGS_TMS_Term(void);

/*===========================================================================*/
/**  @brief Handles the device settings changes
  *
  *  @param[in] None - The MSG_SRC context.
  *
  *  @retval    #SYSTEM_STATUS_OK If successful
  *  @retval    #SYSTEM_STATUS_NOT_OK in case of error.
  */
/*===========================================================================*/
void SETTINGS_TMS_DeviceSettingsChanged(ULONG settings_type, void* settings_payload);
/*===========================================================================*/
/**  @brief Handles the user profile settings changes
  *
  *  @param[in] settings type and payload.
  *
  *  @retval    # None
  *  @retval    # None
  */
/*===========================================================================*/
void SETTINGS_TMS_UserProfileSettingsChanged(ULONG settings_type, void* settings_payload);

/*===========================================================================*/
/**  @brief Handles the storage settings changes
  *
  *  @param[in] settings type and payload.
  *
  *  @retval    # None
  *  @retval    # None
  */
/*===========================================================================*/
void SETTINGS_TMS_StorageSettingsChanged(ULONG settings_type, void* settings_payload);

/*===========================================================================*/
/**  @brief Handles the system settings changes
  *
  *  @param[in] settings type and payload.
  *
  *  @retval    # None
  *  @retval    # None
  */
/*===========================================================================*/
void SETTINGS_TMS_SystemSettingsChanged(ULONG settings_type, void* settings_payload);

/*===========================================================================*/
/**  @brief Handles the CA settings changes
  *
  *  @param[in] settings type and payload.
  *
  *  @retval    # None
  *  @retval    # None
  */
/*===========================================================================*/
void SETTINGS_TMS_CASettingsChanged(ULONG settings_type, void* settings_payload);

/*===========================================================================*/
/**  @brief Handles the boot time setting list
  *
  *  @param[in] settings type and payload.
  *
  *  @retval    # None
  *  @retval    # None
  */
/*===========================================================================*/
void  SETTINGS_TMS_NotifySettingsOnBootup(void);

/*===========================================================================*/
/**  @brief Handles the household id once STB goes to connected mode
  *
  *  @param[in]  household id.
  *
  *  @retval    # None
  */
/*===========================================================================*/
void SETTINGS_TMS_HouseholdIdChanged(void* household_payload);


#ifdef __cplusplus
};
#endif

#endif /* SETTINGS_TMS_H_ */

