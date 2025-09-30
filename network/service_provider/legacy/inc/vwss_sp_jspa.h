/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2014
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
***********************************************************************
*
* Project Name     : MH_VWS
* Task/Module Name :
* File Name        : vwss_sp_jspa.h
* Author           : Saravanan KR
* Description      : Provides JSPA interfaces for VWS
*
***********************************************************************/

#ifndef VWSS_SP_JSPA_H_
#define VWSS_SP_JSPA_H_

#define MAX_JSPA_REQUEST_PROPERTY_LIST      (4)
#define MAX_JSPA_STBINFO_PROPERTY_LIST      (10)
#define MAX_JSPA_HDMIINFO_PROPERTY_LIST     (5)
#define MAX_JSPA_AUDIO_PROPERTY_LIST         (4)
#define MAX_JSPA_VIDEO_PROPERTY_LIST         (4)

#define JSPA_ATTRIBUTES                     "attributes"

#define IS_STARTS_WITH(src, str)    (strncmp(src, str, strlen(str)) == 0)


#define VWSS_JSPA_CMD_PREFIX                "/jspa/"

#define JSPA_QUERY                          ("/jspa/query")
#define JSPA_EVENT_SOURCE_CREATE            ("/jspa/event/source")
#define JSPA_EVENT_REGISTER                 ("/jspa/event/register")
#define JSPA_EVENT_UNREGISTER               ("/jspa/event/unregister")
#define JSPA_EVENT_SOURCE_DELETE            ("/jspa/event/delete")


#define JSPA_QUERY_UNITTEST_POSTEVENT       ("/jspa/query/unittest/postevent")
#define JSPA_QUERY_DEVICE_STBINFO           ("/jspa/query/stbInfo")
#define JSPA_QUERY_DEVICE_VIDEOCONTROL      ("/jspa/query/videoControl")
#define JSPA_QUERY_VGC_VERIFY_PIN           ("/jspa/query/vgc/verifyPin")
#define JSPA_QUERY_VGC_CHANGE_PIN           ("/jspa/query/vgc/changePin")
#define JSPA_QUERY_DEVICE_HDMIINFO          ("/jspa/query/hdmiInfo")
#define JSPA_QUERY_DEVICE_AUDIO_CONTROL     ("/jspa/query/audioControl")
#define JSPA_QUERY_POWER_MANAGER            ("/jspa/query/powerManager")

#define JSPA_QUERY_GET_POWERMODE            "/jspa/query/powerManager/powerMode"
#define JSPA_QUERY_GOTO_STANDBY             "goToStandby"
#define JSPA_QUERY_WAKE_UP                  "wakeUp"
#define JSPA_QUERY_REBOOT                   "reboot"

#define JSON_FIELD_VIDEO_RESOLUTION                 "videoResolution"
#define JSON_FIELD_VIDEO_ASPECT_RATIO               "videoAspectRatio"
#define JSON_FIELD_VIDEO_FORMAT                     "videoFormat"
#define JSON_FIELD_VIDEO_OUTPUT_PRIMARY             "videoOutputPrimary"

typedef enum _JSPA_STANDBY_MODE_
{
    JSPA_STANDBY_MODE_ACTIVE_STANDBDY = 0,
    JSPA_STANDBY_MODE_SHUTDOWN = 1,
    JSPA_STANDBY_MODE_PASSIVE_STANDBY = 2,

    JSPA_STANDBY_MODE_LAST
} EPG_STANDBY_MODE;

typedef enum _JSPA_ERROR_CODES_
{
    JSPA_ERROR_UNDEFINED = 0,

    JSPA_ERROR_INFORMATION_UNAVAILABLE = 1,
    JSPA_ERROR_INVALID_VALUE = 2,
    JSPA_ERROR_READ_ONLY = 3,
    JSPA_ERROR_TIMEOUT = 4,

    JSPA_ERROR_LAST

} JSPA_ERROR_CODES;

#endif /* VWSS_SP_JSPA_H_ */

