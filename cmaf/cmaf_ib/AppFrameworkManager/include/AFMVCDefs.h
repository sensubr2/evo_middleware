/**
* Copyright (c) Synamedia Limited 2022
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
*==================
* AFMVC header
*==================
* @brief This header file has the common definitions required in  AFMVCDBusClient and other related files
*/


#ifndef AFMVCDEFS_H
#define AFMVCDEFS_H

#include "AFMConfigDefs.h"

using namespace cmaf_appframeworkmgr;

/*
**************************************************************************
* List of defines, enums and structures
**************************************************************************
*/

/*****  return status from VC server APIs ****/
#define AFM_VC_FAIL                     (0xFFFFFFFF)
#define AFM_VC_SUCCESS                  (0x0)

#define AFM_VC_CMD_VERSION              (1)
#define AFM_VC_CMD_REGISTER             "REGISTER"
#define AFM_VC_CMD_DEREGISTER           "DEREGISTER"
#define AFM_VC_CMD_APPSTATE             "APPSTATE"

#define AFM_VC_CLIENT_NAME              "AFM"
#define AFM_VC_VERSION_STRING           "version"
#define AFM_VC_CLIENTNAME_STRING        "clientname"
#define AFM_VC_COMMAND_STRING           "command"
#define AFM_VC_PARAMS_STRING            "params"
#define AFM_VC_STATE_STRING             "state"
#define AFM_VC_APPNAME_STRING           "appname"

/***** status of the focus in APP ****/
#define AFM_VC_PREINIT_OTT_APP_IN_FOCUS                        "1"
#define AFM_VC_PREINIT_OTT_APP_OUT_OF_FOCUS                    "0"

#define AFM_VC_VALID_NOTIFICATION_FIELDS                                        \
    {                                                                           \
        AFM_CONFIG_VC_NOTIFICATION_KEY_ACTION_TOKEN,                            \
        AFM_CONFIG_VC_NOTIFICATION_KEY_COMMAND_TOKEN                            \
    };

#define AFM_VC_NOTIFY_DATA_APP_ACTION_MAP \
    {                                                                           \
        { AFM_CONFIG_VC_NOTIFY_DATA_EXECUTE_ALEXA_NOT_SUPPORTED_TOKEN,          \
          AFM_CONFIG_VC_APP_ACTION_DISPLAY_MESSAGE_TIMEOUT_TOKEN,               \
        },                                                                      \
        { AFM_CONFIG_VC_NOTIFY_DATA_EXECUTE_ALEXA_NOT_SUPPORTED_TOKEN,          \
          AFM_CONFIG_VC_APP_ACTION_DISPLAY_MESSAGE_TOKEN,                       \
        },                                                                      \
        { AFM_CONFIG_VC_NOTIFY_DATA_EXIT_TOKEN,                                 \
          AFM_CONFIG_VC_APP_ACTION_EXIT_OTT_APP_TOKEN,                          \
        }                                                                       \
    };

typedef struct _AFM_VCNotifyValidationInfoMap
{
    QString vcInputInfoVal;   /**** Input value to be matched with the corresponding value in VC config ****/
    QString afmAction;        /**** The appropriate action for the given input config value ****/
}tAFM_VCNotifyValidationInfoMap;

#endif // AFMVCDEFS_H
