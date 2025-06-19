/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Panorama                                            *
*  File Name           :  remotediag.h                                        *
*  Author              :  Ashwin Nagaraja                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module which deals with remote diagnostics of STB   *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#ifndef _REMOTEDIAG_H
#define _REMOTEDIAG_H

#define REMOTE_DIAG_PARAMETER_ZERO_INSTANCE    (0)
#define REMOTE_DIAG_PARAMETER_SINGLE_INSTANCE (1)
#define REMOTEDIAG_SUPPORTED_DIMENSION    (0)

#define REMOTE_DIAG_STRING_DATA_MAX_LENGTH (10)

/* This needs to be in sync with the one defined in natpersistentstore.c */
#define AUDIO_DEVICE_OUTPUT_MODE_MASK (0x0040)

#ifdef FEATURE_HDSUPPORT
#define REMOTE_DIAG_HD_PARAMS      PAN_PARAM_S_AV_HD_ASPECT_RATIO,        \
PAN_PARAM_S_AV_HD_CONVERSION_MODE,PAN_PARAM_S_AV_HDMI_RESOLUTION,
#else
#define REMOTE_DIAG_HD_PARAMS
#endif

#ifdef FEATURE_AUTO_STANDBY
#define REMOTE_DIAG_AUTO_STANDBY_PARAM  PAN_PARAM_S_USER_AUTO_STBY_MODE,
#else
#define REMOTE_DIAG_AUTO_STANDBY_PARAM
#endif

#ifdef FEATURE_IP_PDL
#define REMOTE_DIAG_IP_PDL_PARAM PAN_PARAM_S_LAN_i_OIG_IP_ADDRESS,
#else
#define REMOTE_DIAG_IP_PDL_PARAM
#endif

#define REMOTE_DAIG_READ_PARAM_LIST                                    \
       {                            \
            PAN_PARAM_S_CASC_ZIPCODE,                        \
            PAN_PARAM_S_STB_MANUFACTURER,                        \
            PAN_PARAM_S_STB_MODEL_NAME,                        \
            PAN_PARAM_S_STB_HW_VERSION,                        \
            PAN_PARAM_S_STB_BOOT_LOADER_VERSION,                        \
            PAN_PARAM_S_STB_EPG_VERSION,                        \
            PAN_PARAM_S_STB_SW_VERSION,                        \
            PAN_PARAM_S_STAND_BY_DATA,	\
            PAN_PARAM_S_STB_SW_IMAGE_ID,                        \
            PAN_PARAM_S_STB_CA_STB_ID,                        \
            PAN_PARAM_S_INFO_MANUFACTURER_OUI,                        \
            PAN_PARAM_S_STANDBY,                        \
            PAN_PARAM_S_AV_AUDIO_OUTPUT,                        \
            PAN_PARAM_S_HDMI_AUDIO_SETTING,                        \
            PAN_PARAM_S_AV_SPDIF_OUTPUT,                        \
            PAN_PARAM_U_AV_SPDIF_AUDIO_DELAY,                        \
            PAN_PARAM_S_AV_PRI_AUDIO_LANGUAGE,                        \
            PAN_PARAM_S_AV_SEC_AUDIO_LANGUAGE,                        \
            PAN_PARAM_S_AV_SCART_TV_FORMAT,                        \
            PAN_PARAM_S_AV_SD_ASPECT_RATIO,                        \
            PAN_PARAM_S_AV_SD_CONVERSION_MODE,                        \
            PAN_PARAM_S_USER_PRI_SUBTITLE_LANGUAGE,                        \
            PAN_PARAM_S_USER_SEC_SUBTITLE_LANGUAGE,                        \
            PAN_PARAM_S_AV_SCART_AV_CONTROL,                       \
            PAN_PARAM_S_AV_SCART_AUX_STATUS,                      \
            PAN_PARAM_S_STB_MANUFACTURER_ID,                     \
            PAN_PARAM_U_AV_HDMI_AUDIO_DELAY,                  \
            PAN_PARAM_B_EPG_URGENT_MESSAGE_ICON,          \
            PAN_PARAM_U_EPG_REMINDER_NOTIFICATION_TIME,                 \
            PAN_PARAM_B_EPG_REMINDER_AUTO_TUNE,                    \
            PAN_PARAM_S_EPG_LANGUAGE,                      \
            PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL,                \
            PAN_PARAM_S_CASC_ACTIVATION_STATE,                   \
            PAN_PARAM_S_CASC_CARD_ID,                      \
            PAN_PARAM_S_CASC_PAIRING_STATUS,              \
            PAN_PARAM_S_CASC_CAS_ID,                  \
            PAN_PARAM_D_TIME_LOCAL_CURRENT,                \
            PAN_PARAM_S_TIME_LOCAL_ZONE,                   \
            PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT,                   \
            PAN_PARAM_S_USER_RCU_PROTOCOL,                   \
            PAN_PARAM_S_STB_ID,                        \
            REMOTE_DIAG_HD_PARAMS            \
            REMOTE_DIAG_IP_PDL_PARAM                   \
            PAN_PARAM_S_AV_SCART_AUX_VIDEO_FORMAT,              \
            PAN_PARAM_S_USER_AUTO_STBY_MODE,            \
            PAN_PARAM_S_USER_PDL_PLAY_START_MODE, \
            PAN_PARAM_B_USER_SUBTITLES_ACTIVE \
        }

#define REMOTE_DAIG_WRITE_PARAM_LIST                        \
    {                        \
            PAN_PARAM_U_AV_SPDIF_AUDIO_DELAY,                        \
            PAN_PARAM_S_AV_AUDIO_OUTPUT,                        \
            PAN_PARAM_S_AV_PRI_AUDIO_LANGUAGE,                        \
            PAN_PARAM_S_AV_SEC_AUDIO_LANGUAGE,                        \
            PAN_PARAM_S_AV_SCART_TV_FORMAT,                        \
            PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT,                        \
            PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT,                        \
            PAN_PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT,                        \
            PAN_PARAM_U_PVR_SETTINGS_RB_DEPTH,                        \
            PAN_PARAM_S_USER_PRI_SUBTITLE_LANGUAGE,                        \
            PAN_PARAM_S_USER_SEC_SUBTITLE_LANGUAGE,                        \
            PAN_PARAM_B_USER_SUBTITLES_ACTIVE,                        \
            PAN_PARAM_S_AV_SD_ASPECT_RATIO,                        \
            PAN_PARAM_S_AV_SD_CONVERSION_MODE,                        \
            PAN_PARAM_S_HDMI_STATUS,                        \
            PAN_PARAM_S_STANDBY,                        \
            PAN_PARAM_S_AV_SCART_AUX_VIDEO_FORMAT,                     \
            PAN_PARAM_B_EPG_URGENT_MESSAGE_ICON,                      \
            PAN_PARAM_U_EPG_REMINDER_NOTIFICATION_TIME,                     \
            PAN_PARAM_B_EPG_REMINDER_AUTO_TUNE,                    \
            PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT,                       \
            PAN_PARAM_S_EPG_LANGUAGE,                                  \
            PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL,                        \
            REMOTE_DIAG_HD_PARAMS            \
            PAN_PARAM_S_USER_AUTO_STBY_MODE,            \
            PAN_PARAM_S_AV_HDMI_DIGITAL_AUDIO_FORMAT  ,        \
            PAN_PARAM_S_AV_SPDIF_FORMAT,   \
            PAN_PARAM_S_AV_SPDIF_OUTPUT,   \
            PAN_PARAM_S_USER_PDL_PLAY_START_MODE,\
            PAN_PARAM_S_USER_RCU_PROTOCOL,   \
            PAN_PARAM_U_AV_HDMI_AUDIO_DELAY   \
    }

#define REMOTE_DIAG_REMOTE_ACTION_LIST                        \
        {                        \
            COREDIAG_API_ACTION_TYPE_REBOOT,                        \
            COREDIAG_API_ACTION_TYPE_RESTORE_FACTORY_DEFAULTS,                        \
            COREDIAG_API_ACTION_TYPE_FORMAT_HARDDISK                        \
        }

#define PAN_DB_FILE_PATH_LEN (256U)
#define PAN_SET_FILE_PATH_LEN (256U)


typedef enum _REMOTE_DIAG_EVENT
{
    REMOTE_DIAG_EV_INVALID,
    REMOTE_DIAG_SET_PARAMETER,
    REMOTE_DIAG_SET_ACTION
} REMOTE_DIAG_EVENT;

typedef struct _REMOTE_DIAG_PAYLOAD
{
    REMOTE_DIAG_EVENT event;
    ULONG action;
    ULONG client_payload;
    union
    {
        BOOLEAN enable;
        ULONG value;
        VIDEO_MODE video_mode;
        UBYTE string[REMOTE_DIAG_STRING_DATA_MAX_LENGTH];
    } data;
} REMOTE_DIAG_PAYLOAD;

/*******************************************************************************/
/* Function     :   REMOTEDIAG_Init                                            */
/* Description  :   API to initialise remotediagnostics module in Engine       */
/* Returns      :   void                                                       */
/* Parameters   : void                                                         */
/*******************************************************************************/
void REMOTEDIAG_Init(void);

/************************************************************************************/
/* Function     :   REMOTEDIAG_Handler                                              */
/* Description  :   Handler function for handling AP_EV_MISC_PANORAMA_NOTIFICATION  */
/* Returns      :   void                                                            */
/* Parameters   : _in_ ULONG event                                                  */
/*                _in_ void *payload : Payload related to remote diagnostics        */
/************************************************************************************/
void REMOTEDIAG_Handler(_in_ ULONG event, _in_ void *payload);

/**************************************************************************************/
/* Function     :   REMOTEDIAG_SetRemoteActionStatus                                  */
/* Description  :   Set the status of the remote action performed by application      */
/* Returns      :   STATUS : OK if success, else ERROR                                */
/* Parameters   : _in_ REMOTE_ACTION_RESPONSE_EVENT *responce_event */
/**************************************************************************************/
STATUS REMOTEDIAG_SetRemoteActionStatus(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *responce_event);

/**************************************************************************************/
/* Function     :   REMOTEDIAG_DeleteDatabase                                  */
/* Description  :  Delete the Panorama database files when complete NVRAM area is cleared      */
/* Returns      :   STATUS : OK if success, else ERROR                                */
/* Parameters   :  */

STATUS REMOTEDIAG_DeleteDatabase(void);

/**************************************************************************************/
/* Function     :   REMOTEDIAG_HandlePanoramaSoftLaunch                               */
/* Description  :   This method will be triggered when there is a change              */
/*                  in Personnal Bit modified, and handles the dynamic operation      */
/* Returns      :   STATUS : OK if success, else ERROR                                */
/* Parameters   : _in_ FEATURE_ID feature_id                                          */
/**************************************************************************************/
STATUS REMOTEDIAG_HandlePanoramaSoftLaunch(_in_ FEATURE_ID feature_id);

#endif /* _REMOTEDIAG_H */

