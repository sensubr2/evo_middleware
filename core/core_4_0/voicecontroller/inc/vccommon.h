/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Vc                                                  *
*  Task/Module Name    :  Vc API's                                            *
*  File Name           :  vccommon.h
*  Description         :  declarations required across vc files               *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _VC_COMMON_H
#define _VC_COMMON_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#define MAX_FEATURE_STRING_LEN                  (100)
#define MAX_NUM_FEATURES_CONFIGURABLE           (2)

#define COMMAND_STR                             "command"
#define PARAMS_STR                              "params"
#define FEATURES_STR                            "features"
#define VC_JSON_ENABLE                          "enable"

#define ACTIVATEVA_CMD_STR                      "ACTIVATEVA"
#define DEACTIVATEVA_CMD_STR                    "DEACTIVATEVA"

#define CLIENTNAME_AFM                          "AFM"
#define CLIENTNAME_WEB                          "WEB"
#define CLIENTNAME_IUX                          "IUX"
#define MAX_APP_NAME_LEN                        (50U)

#define VC_FEATURE_DIALOG                       (0X01UL) /*System error like CA error has occured or OTT APP is active. Disable the DIALOG feature */
#define VC_FEATURE_ALERT_PLAYBACK               (0X02UL) /*System error like CA error has occured. Disable the ALERT Playback feature */

#define SDK_FEATURE_MASK                        (0x01)
#define MAX_AVS_DB_PATH_LEN                     (256)

#define DEFAULT_AVS_DB_PATH                     "/mnt/flash/alexa/"
#define DEFAULT_MQTT_DB_PATH                    "/mnt/flash/mqtt"

#define RNC_CFG_FILE_NAME                       "rnc.cfg"

typedef struct _VC_SDK_FEATURE_STATUS_INFO
{
    int featureId;
    char featureString[MAX_FEATURE_STRING_LEN];
    bool enabled;
}VC_SDK_FEATURE_STATUS_INFO;

typedef enum
{
    CA_ERROR_OCCURED,        /**** One of the conditianal errors present in the system ****/
    CA_ERROR_CLEARED         /**** No error related to CA present in the system ****/
}CA_ERROR_STATUS;

typedef enum
{
    OTT_APP_INACTIVE,        /**** Current focus is not in any of the OTT Applications ****/
    OTT_APP_ACTIVE,          /**** Current focus is with one of the OTT Applications ****/
    OTT_APP_LAUNCH_STARTED   /**** Current focus is during the transition between QML and OTT Applications ****/
}OTT_APP_STATE;

typedef enum
{
    DEACTIVATE,               /**** DeActivate set of SDK features  *****/
    ACTIVATE                 /**** Activate set of SDK features like ALERT Playback, DIALOG etc... *****/
}FEATURE_STATUS;

typedef enum
{
    LISTENING,               /**** ALEXA IS lISTENING TO USER INPUT  *****/
    THINKING,                /**** ALEXA IS THINKING ON THE USER INPUT *****/
    SPEAKING,                /**** ALEXA IS SPEAKING TO THE USER  *****/
    IDLE,                    /**** ALEXA IS IDLE *****/
    IDLE_INFO                /**** ALEXA RECEIVED IDLE FROM SERVER BUT SOME PLAYBACK OR APL IS HAPPENING, SO AVS WILL RETURN IDLE_INFO ****/
}VC_AVS_STATE;

#ifdef __cplusplus
 #define EXTERNC extern "C"
 #else
 #define EXTERNC
 #endif


#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _VC_COMMON_H */

