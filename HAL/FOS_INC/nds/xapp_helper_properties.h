/*
Copyright ((c)) NDS Limited 2005-2023

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 6
*/

/*
CDI header file for the xapp helper property strings.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_XAPP_PROPERTIES_H__
#define __NDS_CDI_XAPP_PROPERTIES_H__

/* XAPP information property strings. */
#define XAPP_NAME_NETFLIX          "Netflix"
#define XAPP_NAME_AMAZON_PRIME     "AmazonInstantVideo"
#define XAPP_NAME_YOUTUBE          "YouTube"
#define XAPP_NAME_VOLUME           "SystemUIApp"
#define XAPP_NAME_METRO            "WPEBrowser"

#define XAPP_REQUEST_TYPE_VALIDATE_PIN "VALIDATE_PIN"

#define XAPP_RESP_STATUS_OK         "OK"
#define XAPP_RESP_STATUS_NOTOK      "NOT_OK"

#define XAPP_SETTINGS_NAME_COUNTRYCODE         "countryCode"
#define XAPP_SETTINGS_NAME_LANGUAGECODE        "langCode"
#define XAPP_SETTINGS_NAME_NETWORKTYPE         "networkType"
#define XAPP_SETTINGS_NAME_AVPROFILE           "avProfile"
#define XAPP_SETTINGS_NAME_HDMICAPS            "hdmiCaps"
#define XAPP_SETTINGS_NAME_HDMIAUDIOPREF       "hdmiAudioPref"
#define XAPP_SETTINGS_NAME_SPDIFPREF           "spdifAudioPref"
#define XAPP_SETTINGS_NAME_MUTESTATE           "muteState"
#define XAPP_SETTINGS_NAME_DISPLAYRESOLUTION   "displayResolution"
#define XAPP_SETTINGS_NAME_VOLUMELEVEL         "volumeLevel"
#define XAPP_SETTINGS_NAME_TIMEZONE            "timeZone"
#define XAPP_SETTINGS_NAME_HDMI_DELAY          "hdmiAudioDelay"
#define XAPP_SETTINGS_NAME_SPDIF_DELAY         "spdifAudioDelay"
#define XAPP_SETTINGS_NAME_VIDEO_REFRESH_RATE  "videoRefreshRate"
#define XAPP_SETTINGS_NAME_EDID_PRIORITY_LIST  "edidResolutionPriorityList"
#define XAPP_SETTINGS_NAME_MANUFACTURER_ID     "manufacturerId"
#define XAPP_SETTINGS_NAME_MODEL_ID            "modelId"
#define XAPP_SETTINGS_NAME_HARDWARE_ID         "hardwareId"
#define XAPP_SETTINGS_NAME_SMARTCARD_NUMBER    "smartCardNumber"
#define XAPP_SETTINGS_NAME_FRIENDLY            "friendlyName"
#define XAPP_SETTINGS_NAME_SOFTWARE_VERSION    "softwareVersion"
#define XAPP_SETTINGS_NAME_SMARTCARD_NUMBER_EX "smartCardNumberEx"
#define XAPP_SETTINGS_NAME_HOUSEHOLD_ID        "householdId"
#define XAPP_SETTINGS_NAME_DEVICE_ID           "deviceId"
#define XAPP_SETTINGS_NAME_DEVICE_SERIAL_NUMBER "deviceSerialNumber"
#define XAPP_SETTINGS_NAME_CA_STB_ID            "caStbId"


#define XAPP_NETWORK_TYPE_VALUE_ETHERNET       "0"
#define XAPP_NETWORK_TYPE_VALUE_WIFI           "1"

#define XAPP_AVPROFILE_TYPE_VALUE_HD           "0x00001"
#define XAPP_AVPROFILE_TYPE_VALUE_FULLHD       "0x00002"
#define XAPP_AVPROFILE_TYPE_VALUE_HEVC         "0x00004"
#define XAPP_AVPROFILE_TYPE_VALUE_HDR          "0x00008"
#define XAPP_AVPROFILE_TYPE_VALUE_DASH         "0x00010"
#define XAPP_AVPROFILE_TYPE_VALUE_CVBR         "0x00020"
#define XAPP_AVPROFILE_TYPE_VALUE_SURROUND     "0x00040"

#define XAPP_HDMICAPS_TYPE_VALUE_HDCP          "0x00001"
#define XAPP_HDMICAPS_TYPE_VALUE_CEC           "0x00002"
#define XAPP_HDMICAPS_TYPE_VALUE_ARC           "0x00004"

#define XAPP_HDMIAUDIOPREF_TYPE_VALUE_PCM        "0"
#define XAPP_HDMIAUDIOPREF_TYPE_VALUE_DOLBY      "1"
#define XAPP_HDMIAUDIOPREF_TYPE_VALUE_DOLBYPLUS  "2"
#define XAPP_HDMIAUDIOPREF_TYPE_VALUE_AUTO       "3"

#define XAPP_SPDIFPREF_TYPE_VALUE_PCM        "0"
#define XAPP_SPDIFPREF_TYPE_VALUE_DOLBY      "1"
#define XAPP_SPDIFPREF_TYPE_VALUE_DOLBYPLUS  "2"

#define XAPP_MUTESTATE_TYPE_VALUE_OFF        "0"
#define XAPP_MUTESTATE_TYPE_VALUE_ON         "1"

#define XAPP_VOLUME_TYPE_VALUE_MIN           "0"
#define XAPP_VOLUME_TYPE_VALUE_MAX           "100"

/* XAPP Audio delay values applicable for 
   XAPP_SETTING_NAME_HDMI_DELAY 
   XAPP_SETTING_NAME_SPDIF_DELAY
*/

#define XAPP_AUDIODELAY_TYPE_VALUE_MIN        "0"
#define XAPP_AUDIODELAY_TYPE_VALUE_MAX        "200"

#define XAPP_DISPLAYRESOLUTION_TYPE_640x480P           "1"
#define XAPP_DISPLAYRESOLUTION_TYPE_720x480I           "2"
#define XAPP_DISPLAYRESOLUTION_TYPE_720x480P           "3"
#define XAPP_DISPLAYRESOLUTION_TYPE_720x576I           "4"
#define XAPP_DISPLAYRESOLUTION_TYPE_720x576P           "5"
#define XAPP_DISPLAYRESOLUTION_TYPE_1280x720P          "6"
#define XAPP_DISPLAYRESOLUTION_TYPE_1920x1080I         "7"
#define XAPP_DISPLAYRESOLUTION_TYPE_1920x1080P         "8"
#define XAPP_DISPLAYRESOLUTION_TYPE_3840x2160P         "9"
#define XAPP_DISPLAYRESOLUTION_TYPE_AUTO               "254"

#define XAPP_VIDEOREFRESH_RATE_25HZ                    "1"
#define XAPP_VIDEOREFRESH_RATE_50HZ                    "2"
#define XAPP_VIDEOREFRESH_RATE_60HZ                    "3"
#define XAPP_VIDEOREFRESH_RATE_30HZ                    "4"
#define XAPP_VIDEOREFRESH_RATE_29_97HZ                 "5"
#define XAPP_VIDEOREFRESH_RATE_59_94HZ                 "6"
#define XAPP_VIDEOREFRESH_RATE_24HZ                    "7"
#define XAPP_VIDEOREFRESH_RATE_23_976HZ                "8"
#define XAPP_VIDEOREFRESH_RATE_AUTO                    "254"

#define XAPP_VIDEORESOLUTION_REFRESHRATE_3840x2160P_AT_25HZ     "0x91"
#define XAPP_VIDEORESOLUTION_REFRESHRATE_3840x2160P_AT_50HZ     "0x92"
#define XAPP_VIDEORESOLUTION_REFRESHRATE_3840x2160P_AT_60HZ     "0x93"
#define XAPP_VIDEORESOLUTION_REFRESHRATE_3840x2160P_AT_30HZ     "0x94"
#define XAPP_VIDEORESOLUTION_REFRESHRATE_1920x1080P_AT_50HZ     "0x82"
#define XAPP_VIDEORESOLUTION_REFRESHRATE_1920x1080I_AT_50HZ     "0x72"
#define XAPP_VIDEORESOLUTION_REFRESHRATE_1280x720P_AT_50HZ      "0x62"
#define XAPP_VIDEORESOLUTION_REFRESHRATE_720x576P_AT_50HZ       "0x52"
#define XAPP_VIDEORESOLUTION_REFRESHRATE_720x576I_AT_50HZ       "0x42"
#define XAPP_VIDEORESOLUTION_REFRESHRATE_AUTO                   "0xFE"

#define XAPP_KEY_STATE_DOWN                  0u
#define XAPP_KEY_STATE_UP                    1u

#define XAPP_PAYLOAD_TYPE_DISPLAY_MSG                   "DISPLAY_MSG"
#define XAPP_PAYLOAD_TYPE_DISPLAY_MSG_TIMEOUT           "DISPLAY_MSG_TIMEOUT"
#define XAPP_PAYLOAD_TYPE_REMOVE_MSG                    "REMOVE_MSG"
#define XAPP_PAYLOAD_TYPE_DIAL_LAUNCH_PARAM_UPDATE      "DIAL_LAUNCH_PARAM_UPDATE"
#define XAPP_PAYLOAD_TYPE_METRO_LAUNCH_PARAM_UPDATE     "BROWSER_APP_LAUNCH_PARAMS"
#define XAPP_PAYLOAD_TYPE_REMOVE_ALL_MSG                "REMOVE_ALL_MSG"

#endif /* __NDS_CDI_XAPP_PROPERTIES_H__ */
/* End of File. */
