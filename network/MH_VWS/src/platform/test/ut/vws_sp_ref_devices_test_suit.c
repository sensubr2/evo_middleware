#include "vws_test_internal.h"
#include "type.h"
#include <fcntl.h>

#include "apicagen.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "xtv1_037.h"
#include "appbase.h"
#include "streamstate.h"
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
#include "xtvreviewbuffer.h"
#endif
#include "remoteaction.h"
#include "vws_test_util.h"
#include "dp_api.h"
#include "vws_cmn_cfg.h"
#include "dp_query.h"
#include "vwss_api_types.h"

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */

#ifdef FEATURE_WIFI_AP_SUPPORT
#include "wifi_accesspoint.h"
#endif

/**
 *  Unit test cases for "/devices" uri patterns of the REF apis.
 *
 *{deviceId}        = string
 *{displaySurface}  = string    ["main","pip",?]
 *{sessionId}       = string
 *{applicationId}   = string
 *{settingName}     = string    [?]
 *
 **********************************************************************
 * uri patterns:
 *-----------------------------
 * "/devices"                                                [GET]
 * "/devices/{deviceId}"                                     [GET]
 * "/devices/{deviceId}/playout/{displaySurface}"            [PUT,GET]
 * "/devices/{deviceId}/playout/{displaySurface}/volume"     [PUT,GET]
 * "/devices/{deviceId}/playout/{displaySurface}/position"   [PUT,GET]
 * "/devices/{deviceId}/playout/{displaySurface}/speed"      [PUT,GET]
 * "/devices/{deviceId}/playsessions"                        [GET,POST,DELETE]
 * "/devices/{deviceId}/playsessions/{sessionId}"            [GET,POST,DELETE]
 * "/devices/{deviceId}/applications"                        [DELETE,POST,GET]
 * "/devices/{deviceId}/applications/{applicationId}"        [PUT,GET]
 * "/devices/{deviceId}/key"                                 [PUT]
 * "/devices/{deviceId}/ui/dialogue"                         [GET]
 * "/devices/{deviceId}/settings"                            [PUT,GET]
 * "/devices/{deviceId}/settings/{settingName}"              [GET]
 * "/devices/{deviceId}/settings/activeLNBMode"              [GET]
 * "/devices/{deviceId}/settings/LNBs"                       [PUT,GET]
 * "/devices/{deviceId}/settings/tuners"                     [GET]
 * "/devices/{deviceId}/settings/tuners/tunerId"             [GET]
 * "/devices/{deviceId}/settings/broadcastNetworks"      [GET]
 * "/devices/{deviceId}/settings/broadcastNetworks/{networkId}/broadcastEntryPoints"    [GET]
 * "/devices/{deviceId}/settings/tuners/tuneToBroadcastEntryPoint"             [PUT]
 * "/devices/{deviceId}/settings/broadcastNetworks/{networkId}/broadcastEntryPoints/{broadcastEntryPointId}"    [PUT]
 *."/devices/113c7d/settings/network/wifi/operatingStatus"    [PUT]
 *."/devices/{deviceId}/settings/network/wifi/accessPoint"    [PUT]
 *."/devices/{deviceId}/settings/network/wifi/scanning"       [DELETE]
 * "/devices/{deviceId}/settings/network/wifi/connection"   [PUT, DELETE]
 * "/devices/{deviceId}/settings/network/wifi/wpsRegistration"   [DELETE]
 * "/devices/{deviceId}/settings/network/wifi/accessPoints       [GET]
 * "/devices/{deviceId}/settings/network/wifi                    [GET]
 * "/devices/{deviceId}/settings/network                         [GET]
 * "/devices/{deviceId}/settings/network/ethernet                   [GET]
 * "/devices/{deviceId}/settings/userBands"                  [GET]
 * "/devices/{deviceId}/settings/userBandSettings"           [PUT]
 * "/devices/{deviceId}/settings/deviceMode"                 [PUT]
 * "/devices/{deviceId}/BmailMessages                        [GET]
 * "/devices/{deviceId}/BmailMessages/{bmailid}              [PUT,DELETE]
 * "/devices/{deviceId}/settings/signalMonitor                      [POST]
 * "/devices/{deviceId}/settings/signalMonitor/{monitorSessionId}   [DELETE]
 * "/devices/{deviceId}/settings/frontpanelDisplay"          [PUT]
 * "/devices/{deviceId}/deviceQuota"                         [GET]
 * "/devices/{deviceId}/deploymentMode"                         [GET]
 * "/devices/{deviceId}/deploymentMode"                         [PUT]
 **********************************************************************
*/

#if 1
    #define TEST_PRINT(msg)         printf("%s:%d: ",__FUNCTION__,__LINE__);printf msg;printf("\n");
#else
    #define TEST_PRINT(msg)
#endif

/*
 * char       - "12345678"
 * %02x (hex) - 3132333435363738
*/
#define REF_DEVICES_URI                         "/devices"
#define REF_DEVICES_URI_INVALID                 "/dev_XYZ_ices"

#define REF_DEVICE_ID_URI                               "/devices/3132333435363738"

/************** QUERY *************/
#define REF_DEVICES_QUERY_PARAM                         "instanceId=PEL%3APVR%3A%2F%2F16&startingPosition=0"
#define REF_DEVICES_PLAY_SESSION_QUERY_PARAM_VALID     "instanceId=PEL%3APVR%3A%2F%2F3221225473&transcodeProfile=Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps"
#define REF_DEVICES_QUERY_PARAM_INVALID1           "instanceId=PEL:PVR://BDFRFRGASDFH&transcodeProfile=Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps"
#define REF_DEVICES_PLAY_SESSION_TRANSCODE_PROFILE_INVALID   "instanceId=PEL%3APVR%3A%2F%2F3221225473&transcodeProfile=Profile_AVC_BP_L4_AAC_ADTS_HE_25FPS_16X9_2048Kbps"
#define REF_DEVICES_PLAY_SESSION_LPP_QUERY_PARAM_VALID      "playPosition=100"
#define REF_DEVICES_PLAY_SESSION_LPP_QUERY_PARAM_INVALID    "playPosition=ssxfgd"
#define REF_DEVICE_ID_URI_INVALID                       "/devices/3132333435363739"
#define REF_DEVICES_QUERY_PARAM_LIVE_SESSION_INAVLID  "channelId=dvb://ac.1.1&transcodeProfile=AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps"

#define REF_DEVICES_WIFI_ALLOW_DUP_SSID_VALID             "allowDuplicateSSIDs=true"
#define REF_DEVICES_WIFI_ALLOW_DUP_SSID_INVALID           "allowDuplicateSSIDs=XYW"

#define REF_DEVICES_PLAYSESSIONS_URI                    "/devices/3132333435363738/playsessions"
#define REF_DEVICES_PLAYSESSIONS_URI_INVALID            "/devices/3132333435363738/play_XYZ_sessions"
#define REF_DEVICES_PLAYSESSIONS_SESSIONID_URI          "/devices/3132333435363738/playsessions/1"
#define REF_DEVICES_PLAYSESSIONS_SESSIONID_KEEPALIVE    "/devices/3132333435363738/playsessions/1/keepAlive"

#define REF_DEVICES_APPLICATIONS_URI            "/devices/3132333435363738/applications"
#define REF_DEVICES_APPLICATIONS_APPID_URI            "/devices/3132333435363738/applications/applicationId"

#define REF_DEVICES_KEY_URI                     "/devices/3132333435363738/key"
#define REF_DEVICES_KEY_INVALID_URI             "/devices/3132333435363738/keyss"

#define REF_DEVICES_DIALOGUE_URI                      "/devices/3132333435363738/ui/dialogue"
#define REF_DEVICES_DIALOGUE_URI_INVALID_1            "/devices/3132333435363738/ui/dialogue123"
#define REF_DEVICES_DIALOGUE_URI_INVALID_2            "/devices/3132333435363738/ui/DIALOGUE"

#define REF_DEVICES_SETTINGS_URI                "/devices/3132333435363738/settings"
#define REF_DEVICES_SETTINGS_INVALID_URI                "/devices/3132333435363738/settings123"
#define REF_DEVICES_SETTING_FTISETUPDONE_URI            "/devices/3132333435363738/settings/ftiSetupDone"
#define REF_DEVICES_SETTING_FTISETUPDONE_INVALID_URI    "/devices/3132333435363738/settings/ftiSetupDone123"
#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI            "/devices/3132333435363738/settings/videoOutputSettings"
#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_INVALID_URI            "/devices/3132333435363738/settings/videoOutputSettings123"
#define REF_DEVICES_SETTING_VIDEO_RESOLUTION_URI            "/devices/3132333435363738/settings/videoResolution"
#define REF_DEVICES_SETTING_VIDEO_RESOLUTION_INVALID_URI    "/devices/3132333435363738/settings/videoResolution123"
#define REF_DEVICES_SETTING_VIDEO_OUTPUT_URI            "/devices/3132333435363738/settings/videoOutput"
#define REF_DEVICES_SETTING_VIDEO_OUTPUT_INVALID_URI    "/devices/3132333435363738/settings/videoOutput123"
#define REF_DEVICES_SETTING_VIDEO_ASPECT_RATIO_URI            "/devices/3132333435363738/settings/videoAspectRatio"
#define REF_DEVICES_SETTING_VIDEO_ASPECT_RATIO_INVALID_URI    "/devices/3132333435363738/settings/videoAspectRatio123"
#define REF_DEVICES_SETTING_VIDEO_TV_FORMAT_URI            "/devices/3132333435363738/settings/videoTvFormat"
#define REF_DEVICES_SETTING_VIDEO_TV_FORMAT_INVALID_URI    "/devices/3132333435363738/settings/videoTvFormat123"
#define REF_DEVICES_SETTING_DISPLAY_VALID_URI              "/devices/3132333435363738/settings/displayName"
#define REF_DEVICES_SETTING_DISPLAY_INVALID_URI            "/devices/3132333435363738/settings/displayName123"
#define REF_DEVICES_SETTINGS_NETWORKS_URI                         "/devices/3132333435363738/settings/broadcastNetworks"
#define REF_DEVICES_SETTINGS_NETWORKS_INVALID_URI           "/devices/3132333435363738/settings/broadcastNetworks123"
#define REF_DEVICES_SETTINGS_ENTRYPOINTS_URI                      "/devices/3132333435363738/settings/broadcastNetworks/1/broadcastEntryPoints"
#define REF_DEVICES_SETTINGS_ENTRYPOINTS_INVALID_URI_1        "/devices/3132333435363738/settings/broadcastNetworks/1/broadcastEntryPointsxy"
#define REF_DEVICES_SETTINGS_ENTRYPOINTS_INVALID_URI_2        "/devices/3132333435363738/settings/broadcastNetworks/broadcastEntryPoints"
#define REF_DEVICES_SETTINGS_ENTRYPOINT_ID_URI                      "/devices/3132333435363738/settings/broadcastNetworks/1/broadcastEntryPoints/65555"
#define REF_DEVICES_SETTINGS_ENTRYPOINT_ID_INVALID_URI_1                      "/devices/3132333435363738/settings/broadcastNetworks/1xyz/broadcastEntryPoints/65555"
#define REF_DEVICES_SETTINGS_ENTRYPOINT_ID_INVALID_URI_2                      "/devices/3132333435363738/settings/broadcastNetworks/1/broadcastEntryPoints/65555xyz"
#define REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI            "/devices/3132333435363738/settings/adultFilteringEnabled"
#define REF_DEVICES_SETTING_ADULTFILTERINGENABLED_INVALID_URI    "/devices/3132333435363738/settings/adultFilteringEnabled123"

#define REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_URI            "/devices/3132333435363738/settings/audioOutputSettings"
#define REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_INVALID_URI            "/devices/3132333435363738/settings/audioOutputSettings123"

#define REF_DEVICES_PLAYOUT_MAIN_URI            "/devices/3132333435363738/playout/main"
#define REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI     "/devices/3132333435363738/playout/main/volume"
#define REF_DEVICES_PLAYOUT_MAIN_POSITION_URI   "/devices/3132333435363738/playout/main/position"
#define REF_DEVICES_PLAYOUT_MAIN_SPEED_URI      "/devices/3132333435363738/playout/main/speed"
#define REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE      "/devices/3132333435363738/playout/main/audioTrackChange"
#define REF_DEVICES_DIALOGUE_INVALID_URI            "/devices/3132333435363738/ui"
#define REF_DEVICES_PLAYOUT_MAIN_URI_INVALID_1              "/devices/3132333435363738/playout/xyz"
#define REF_DEVICES_PLAYOUT_MAIN_URI_INVALID_2              "/devices/3132333435363738/playout"
#define REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_URI         "/devices/3132333435363738/playout/_main_/volume"
#define REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_URI_2       "/devices/3132333435363738/playout/main/volume/somename"
#define REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_URI_3       "/devices/3132333435363738/playout/main/volume_"
#define REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_1     "/devices/3132333435363738/playout/main/position/somename"
#define REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_2     "/devices/3132333435363738/playout/main/position123"
#define REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_1        "/devices/3132333435363738/playout/main/speed/somename"
#define REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_2        "/devices/3132333435363738/playout/main/speed2"
#define REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_INVALID_URI      "/devices/3132333435363738/playout/main/audio_Track_Change"

#define REF_DEVICES_SETTINGS_TUNERS_VALID_URI                "/devices/3132333435363738/settings/tuners"
#define REF_DEVICES_SETTINGS_TUNERS_INVALID_URI              "/devices/3132333435363738/settings/tuners123"
#define REF_DEVICES_SETTINGS_VALID_TUNER_ID                 "/devices/3132333435363738/settings/tuners/tuner0"
#define REF_DEVICES_SETTINGS_INVALID_TUNER_ID              "/devices/3132333435363738/settings/tuners/tuner1a"
#define REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_URI        "/devices/3132333435363738/settings/tuneToBroadcastEntryPoint"
#define REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_INVALID_URI      "/devices/3132333435363738/settings/tuneToEntryPoint"

#define REF_DEVICES_SETTING_NETWORK_ETHERNET_VALID_URI            "/devices/3132333435363738/settings/network/ethernet/"
#define REF_DEVICES_SETTING_NETWORK_ETHERNET_INVALID_URI    "/devices/3132333435363738/settings/network/ethernet123/"

#define REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_URI      "/devices/3132333435363738/settings/network/preference"
#define REF_DEVICES_SETTING_NETWORK_PREFERENCE_INVALID_URI    "/devices/3132333435363738/settings/network/preferenceXYZ"

#define REF_DEVICES_STATUS_URI                                "/devices/3132333435363738/deviceStatus"
#define REF_DEVICES_STATUS_INVALID_URI                        "/devices/3132333435363738/deviceStatusXyz"
#define REF_DEVICES_STATUS_INVALID_URI_2                      "/devices/3132333435363738/deviceStatus/xyz"

#define REF_DEVICES_QUOTA_URI                                "/devices/3132333435363738/deviceQuota"
#define REF_DEVICES_QUOTA_INVALID_URI                        "/devices/3132333435363738/deviceQuotaXyz"
#define REF_DEVICES_QUOTA_INVALID_URI_2                      "/devices/3132333435363738/deviceQuota/xyz"

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
#define REF_DEVICES_SETTINGS_WIFI_OPERATING_STATUS_VALID_URI                "/devices/3132333435363738/settings/network/wifi/operatingStatus"
#define REF_DEVICES_SETTINGS_WIFI_OPERATING_STATUS_INVALID_URI              "/devices/3132333435363738/settings/network/wifi/operatingStatusxyz"
#define REF_DEVICES_SETTINGS_WIFI_ACCESS_POINTS_VALID_URI                "/devices/3132333435363738/settings/network/wifi/accessPoints"
#define REF_DEVICES_SETTINGS_WIFI_ACCESS_POINTS_INVALID_URI              "/devices/3132333435363738/settings/network/wifi/accessPoints123"
#define REF_DEVICES_SETTINGS_WIFI_SCANNING_VALID_URI                "/devices/3132333435363738/settings/network/wifi/scanning"
#define REF_DEVICES_SETTINGS_WIFI_SCANNING_INVALID_URI              "/devices/3132333435363738/settings/network/wifi/scanningabc"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_URI                                "/devices/3132333435363738/settings/network/wifi/connection"
#define REF_DEVICES_SETTINGS_WIFI_CONNECT_NW_URI                                "/devices/3132333435363738/settings/network/wifi/connection/1a:2b:3c:4d:5e:6f"
#define REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_URI_1                      "/devices/3132333435363738/settings/network123/wifi/connection"
#define REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_URI_2                      "/devices/3132333435363738/settings/network/wifi123/connection"
#define REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_URI_3                      "/devices/3132333435363738/settings/network/wifi/connection123"
#define REF_DEVICES_SETTINGS_WIFI_CANCEL_WPS_REGISTRATION_URI                "/devices/3132333435363738/settings/network/wifi/wpsRegistration"
#define REF_DEVICES_SETTINGS_NETWORK_WIFI_ACCESSPOINTS_VALID_URI        "/devices/3132333435363738/settings/network/wifi/accessPoints"
#define REF_DEVICES_SETTINGS_NETWORK_WIFI_ACCESSPOINTS_INVALID_URI        "/devices/3132333435363738/settings/network/wifi/accessPoint123"
#define REF_DEVICES_SETTINGS_NETWORK_WIFI_VALID_URI        "/devices/3132333435363738/settings/network/wifi"
#define REF_DEVICES_SETTINGS_NETWORK_WIFI_INVALID_URI        "/devices/3132333435363738/settings/networks/wifi"
#define REF_DEVICES_SETTINGS_NETWORK_VALID_URI        "/devices/3132333435363738/settings/network"
#define REF_DEVICES_SETTINGS_NETWORK_INVALID_URI        "/devices/3132333435363738/settings/network234"

#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
#ifdef FEATURE_WIFI_AP_SUPPORT
#define REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_URI        "/devices/3132333435363738/settings/network/wifiGWAccessPoint/operatingStatus"
#define REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_INVALID_URI      "/devices/3132333435363738/settings/network/wifiGWAccessPoint/operatingStatus123"
#define REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI        "/devices/3132333435363738/settings/network/wifiGWAccessPoint/configuration"
#define REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_INVALID_URI      "/devices/3132333435363738/settings/network/wifiGWAccessPoint/configuration123"
#endif /*FEATURE_WIFI_AP_SUPPORT */
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#define REF_DEVICES_SETTINGS_DHCP_SERVER_URI        "/devices/3132333435363738/settings/network/dhcpServer"
#define REF_DEVICES_SETTINGS_DHCP_SERVER_INVALID_URI        "/devices/3132333435363738/settings/network/dhcpServer123"
#endif
#define REF_DEVICES_SETTINGS_USERBANDS_URI                   "/devices/3132333435363738/settings/userBands"
#define REF_DEVICES_SETTINGS_USERBANDS_INVALID_URI           "/devices/3132333435363738/settings/userBands123"
#define REF_DEVICES_SETTINGS_USERBANDS_UPDATE_URI            "/devices/3132333435363738/settings/userBandSettings"
#define REF_DEVICES_SETTINGS_USERBANDS_UPDATE_INVALID_URI    "/devices/3132333435363738/settings/userBandSettings123"

#define REF_DEVICES_SETTINGS_FRONTPANEL_URL              "/devices/3132333435363738/settings/frontpanelDisplay"
#define REF_DEVICES_SETTINGS_FRONTPANEL_INVALID_URL      "/devices/3132333435363738/settings/frontpanelDisplay123"

#ifdef FEATURE_BMAIL
#define REF_DEVICES_BMAILMESSAGES_VALID_URI                            "/devices/3132333435363738/bmailMessages"
#define REF_DEVICES_BMAILMESSAGES_INVALID_URI                          "/devices/3132333435363738/bmailMessageXYZ"
#define REF_DEVICES_BMAILMESSAGES_BMAIL_ID_VALID_URI                   "/devices/3132333435363738/bmailMessages/12345"
#define REF_DEVICES_BMAILMESSAGES_BMAIL_ID_INVALID_URI                 "/devices/3132333435363738/bmailMessageXYZ/12345"
#define REF_DEVICES_BMAILMESSAGES_BMAIL_ID_INVALID_URI_1               "/devices/3132333435363738/bmailMessageXYZ/abcd"

#define REF_DEVICES_BMAILMESSAGES_VALID_PAYLOAD   "{ \
                                                    \"op\": \"replace\", \
                                                    \"path\": \"/devices/me/bmailMessages/12345\", \
                                                    \"bmailMessageProperties\": [ \
                                                        { \
                                                           \"isRead\": true \
                                                        } \
                                                    ] \
                                                  }"

#define REF_DEVICES_BMAILMESSAGES_INVALID_PAYLOAD_1   "{ \
                                                    \"op\": \"replace\", \
                                                    \"path\": \"/devices/me/bmailMessages/12345\", \
                                                    \"bmailMessagePropertiesABC\": [ \
                                                        { \
                                                           \"isRead\": true \
                                                        } \
                                                    ] \
                                                  }"

#define REF_DEVICES_BMAILMESSAGES_INVALID_PAYLOAD_2   "{ \
                                                    \"op\": \"replace\", \
                                                    \"path\": \"/devices/me/bmailMessages/12345\", \
                                                    \"bmailMessageProperties\": [ \
                                                        { \
                                                           \"is_Read\": true \
                                                        } \
                                                    ] \
                                                  }"

#define REF_DEVICES_BMAILMESSAGES_INVALID_PAYLOAD_3   "{ \
                                                    \"op\": \"replace\", \
                                                    \"path\": \"/devices/me/bmailMessages/12345\", \
                                                    \"bmailMessageProperties\": [ \
                                                        { \
                                                           \"is_Read\":\" true\" \
                                                        } \
                                                    ] \
                                                  }"
#endif

#define REF_DEVICES_SETTINGS_USERBANDS_VALID_PAYLOAD    "[{\
                                                \"id\": \"0\",\
                                                \"frequency\": 1210,\
                                                \"tunerId\": \"0\"\
                                            },{\
                                                \"id\": \"1\",\
                                                \"frequency\": 1420,\
                                                \"tunerId\": \"1\"\
                                            },{\
                                                \"id\": \"2\",\
                                                \"frequency\": 1680,\
                                                \"tunerId\": \"0\"\
                                            },{\
                                                \"id\": \"3\",\
                                                \"frequency\": 2040,\
                                                \"tunerId\": \"0\"\
                                            },{\
                                                \"id\": \"4\",\
                                                \"frequency\": 0,\
                                                \"tunerId\": \"0\"\
                                            },{\
                                                \"id\": \"5\",\
                                                \"frequency\": 0,\
                                                \"tunerId\": \"0\"\
                                            },{\
                                                \"id\": \"6\",\
                                                \"frequency\": 0,\
                                                \"tunerId\": \"0\"\
                                            },{\
                                                \"id\": \"7\",\
                                                \"frequency\": 0,\
                                                \"tunerId\": \"0\"\
                                            }]"

#define REF_DEVICES_SETTINGS_USERBANDS_INVALID_PAYLOAD_1    "[{\
                                                \"id\": \"0\",\
                                                \"frequency\": 1210,\
                                                \"tunerId\": \"2\"\
                                            }]"

#define REF_DEVICES_SETTINGS_USERBANDS_INVALID_PAYLOAD_2    "{\
                                                \"id\": \"0\",\
                                                \"frequency\": 1210,\
                                                \"tunerId\": \"2\"\
                                            }"

#define REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_PAYLOAD    "{\
                                                               \"transportStreamType\" : \"satellite_dvb_s\",\
                                                               \"broadcastEntryPointName\" : \"DVB_S\",\
                                                               \"tsDeliveryParameters\": \
                                                                       {\
                                                                       \"modulationType\": \"qpsk\",\
                                                                       \"modulationSystem\": \"dvb_s\",\
                                                                       \"frequency\": 17899520 ,\
                                                                       \"symbolRate\": 2576384,\
                                                                       \"polarisation\":\"horizontal\",\
                                                                       \"westEastFlag\": \"west\",\
                                                                       \"orbitalPosition\": 112 ,\
                                                                       \"rollOfFactor\": \"roll_of_0_35\",\
                                                                       \"fecInner\": \"fec_inner_3_4\",\
                                                                       \"name\" : \"11373-H-S-27\"\
                                                                       }\
                                                              }"

#define REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_INVALID_PAYLOAD_1    "{\
                                                               \"transportStreamType\" : \"satellite_dvb_s\",\
                                                               \"broadcastEntryPointName\" : \"DVB_S\",\
                                                               \"tsDeliveryParameters\": \
                                                                       {\
                                                                       \"modulationType\": \"nsk\",\
                                                                       \"modulationSystem\": \"dvb_s\",\
                                                                       \"frequency\": 17899520,\
                                                                       \"symbolRate\": 2576384,\
                                                                       \"polarisation\":\"horizontal\",\
                                                                       \"westEastFlag\": \"west\",\
                                                                       \"orbitalPosition\": \"112\",\
                                                                       \"rollOfFactor\": \"roll_of_0_35\",\
                                                                       \"fecInner\": \"fec_inner_3_4\",\
                                                                       \"name\" : \"11373-H-S-27\"\
                                                                       }\
                                                              }"

#define REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_INVALID_PAYLOAD_2    "{\
                                                               \"transportStreamType\" : \"satellite_dvb_s\",\
                                                               \"broadcastEntryPointName\" : \"DVB_S\",\
                                                               \"tsDeliveryParameters\": \
                                                                       {\
                                                                       \"modulationType\": \"qpsk\",\
                                                                       \"modulationSystem\": \"dvb_s\",\
                                                                       \"symbolRate\": 2576384,\
                                                                       \"polarisation\":\"horizontal\",\
                                                                       \"westEastFlag\": \"west\",\
                                                                       \"orbitalPosition\": \"112\",\
                                                                       \"rollOfFactor\": \"roll_of_0_35\",\
                                                                       \"fecInner\": \"fec_inner_3_4\",\
                                                                       \"name\" : \"11373-H-S-27\"\
                                                                       }\
                                                              }"

#define REF_DEVICES_SETTINGS_ENTRYPOINT_ID_VALID_PUT_PAYLOAD_1    "{\
                                                               \"transportStreamType\" : \"satellite_dvb_s\",\
                                                               \"broadcastEntryPointFlag\": [ \
                                                                  { \
                                                                    \"defaultEntryPoint\": true\
                                                                  }\
                                                                ],\
                                                               \"tsDeliveryParameters\": \
                                                                       {\
                                                                       \"modulationType\": \"qpsk\",\
                                                                       \"modulationSystem\": \"dvb_s\",\
                                                                       \"frequency\": 17899520 ,\
                                                                       \"symbolRate\": 2576384,\
                                                                       \"polarisation\":\"horizontal\",\
                                                                       \"westEastFlag\": \"west\",\
                                                                       \"orbitalPosition\": 112 ,\
                                                                       \"rollOfFactor\": \"roll_of_0_35\",\
                                                                       \"fecInner\": \"fec_inner_3_4\"\
                                                                       }\
                                                              }"

#define REF_DEVICES_SETTINGS_ENTRYPOINT_ID_VALID_PUT_PAYLOAD_2    "{\
                                                               \"transportStreamType\" : \"satellite_dvb_s\",\
                                                               \"broadcastEntryPointFlag\": [\
                                                                  {\
                                                                    \"defaultEntryPoint\": false\
                                                                  }\
                                                                ],\
                                                               \"tsDeliveryParameters\": \
                                                                       {\
                                                                       \"modulationType\": \"qpsk\",\
                                                                       \"modulationSystem\": \"dvb_s\",\
                                                                       \"frequency\": 17899520 ,\
                                                                       \"symbolRate\": 2576384,\
                                                                       \"polarisation\":\"horizontal\",\
                                                                       \"westEastFlag\": \"west\",\
                                                                       \"orbitalPosition\": 112 ,\
                                                                       \"rollOfFactor\": \"roll_of_0_35\",\
                                                                       \"fecInner\": \"fec_inner_3_4\"\
                                                                       }\
                                                              }"

#define REF_DEVICES_SETTINGS_ENTRYPOINT_ID_INVALID_PUT_PAYLOAD_1    "{\
                                                               \"transportStreamType\" : \"satellite_dvb_s\",\
                                                               \"tsDeliveryParameters\": \
                                                                       {\
                                                                       \"modulationType\": \"qpsk\",\
                                                                       \"modulationSystem\": \"dvb_s\",\
                                                                       \"frequency\": 17899520 ,\
                                                                       \"symbolRate\": 2576384,\
                                                                       \"polarisation\":\"horizontal\",\
                                                                       \"westEastFlag\": \"west\",\
                                                                       \"orbitalPosition\": 112 ,\
                                                                       \"rollOfFactor\": \"roll_of_0_35\",\
                                                                       \"fecInner\": \"fec_inner_3_4\"\
                                                                       }\
                                                              }"

#define REF_DEVICES_SETTINGS_ENTRYPOINT_ID_INVALID_PUT_PAYLOAD_2    "{\
                                                               \"transportStreamType\" : \"satellite_dvb_s\",\
                                                               \"broadcastEntryPointFlag\": [\
                                                                  {\
                                                                    \"defaultEntryPoint\": false\
                                                                  }\
                                                                ],\
                                                               \"tsDeliveryParameters\": \
                                                                       {\
                                                                       \"modulationType\": \"psk\",\
                                                                       \"modulationSystem\": \"dvb_s\",\
                                                                       \"frequency\": 17899520 ,\
                                                                       \"symbolRate\": 2576384,\
                                                                       \"polarisation\":\"horizontal\",\
                                                                       \"westEastFlag\": \"west\",\
                                                                       \"orbitalPosition\": 112 ,\
                                                                       \"rollOfFactor\": \"roll_of_0_35\",\
                                                                       \"fecInner\": \"fec_inner_3_4\"\
                                                                       }\
                                                              }"

#define REF_DEVICES_SETTINGS_LNB_MODE_GET_VALID_URI                "/devices/3132333435363738/settings/activeLNBMode"
#define REF_DEVICES_SETTINGS_LNB_MODE_GET_INVALID_URI                "/devices/3132333435363738/settings/activeLNBMode123"

#define REF_DEVICES_SETTINGS_LNB_GET_VALID_URI                "/devices/3132333435363738/settings/LNBs"
#define REF_DEVICES_SETTINGS_LNB_ID_PUT_VALID_URI             "/devices/3132333435363738/settings/LNBs/0"
#define REF_DEVICES_SETTINGS_LNB_PUT_VALID_URI                "/devices/3132333435363738/settings/LNBs"

#define REF_DEVICES_SETTINGS_LNB_PUT_VALID_DCSS_URI           "/devices/3132333435363738/settings/LNBs/dcssLNB"
#define REF_DEVICES_SETTINGS_LNB_PUT_INVALID_DCSS_URI         "/devices/3132333435363738/settings/LNBs/dcssLNB123"
#define REF_DEVICES_SETTINGS_LNB_VALID_DCSS_PAYLOAD           "{}"

#define REF_DEVICES_SETTINGS_LNB_VALID_PAYLOAD_1    "[ \
                                        { \"id\": 0, \
                                          \"lnbType\": \"universal\", \
                                          \"polarisationMode\": \"voltage\", \
                                          \"loFrequency\": 9750, \
                                          \"hiFrequency\": 10600, \
                                          \"orbitalPosition\": 0,\
                                          \"westEastFlag\": \"east\",\
                                          \"diSEqCPort\": \"DiSEqC A\", \
                                          \"satCRNumber\": 0, \
                                          \"enable22KhzTone\": true \
                                        }]"
#define REF_DEVICES_SETTINGS_LNB_ID_VALID_PAYLOAD_1    "{\"lnbType\": \"universal\", \
                                          \"polarisationMode\": \"voltage\", \
                                          \"loFrequency\": 9750, \
                                          \"hiFrequency\": 10600, \
                                          \"orbitalPosition\": 0,\
                                          \"westEastFlag\": \"east\",\
                                          \"diSEqCPort\": \"DiSEqC A\", \
                                          \"satCRNumber\": 0, \
                                          \"enable22KhzTone\": true \
                                        }"
#define REF_DEVICES_SETTINGS_LNB_ID_INVALID_PAYLOAD_1  "{ \
                                          \"polarisationMode\": \"voltage\", \
                                          \"loFrequency\": 9750, \
                                          \"hiFrequency\": 10600, \
                                          \"diSEqCPort\": \"DiSEqC A\", \
                                          \"satCRNumber\": 0, \
                                          \"enable22KhzTone\": true \
                                        }"

#define REF_DEVICES_SETTINGS_LNB_ID_INVALID_PAYLOAD_2  "{ \
                                          \"lnbType\": \"vh\", \
                                          \"loFrequency\": 9750, \
                                          \"hiFrequency\": 10600, \
                                          \"diSEqCPort\": \"DiSEqC A\", \
                                          \"satCRNumber\": 0, \
                                          \"enable22KhzTone\": true \
                                        }"

#define REF_DEVICES_SETTINGS_LNB_INVALID_PAYLOAD_1  "[{ \
                                          \"lnbType\": \"vh\", \
                                          \"polarisationMode\": \"voltage\", \
                                          \"loFrequency\": 9750, \
                                          \"hiFrequency\": 10600, \
                                          \"diSEqCPort\": \"DiSEqC A\", \
                                          \"satCRNumber\": 0, \
                                          \"enable22KhzTone\": true \
                                        }]"

#define REF_DEVICES_SETTINGS_LNB_INVALID_PAYLOAD_2  "[{ \
                                          \"lnbType\": \"xyz\", \
                                          \"polarisationMode\": \"xyz\", \
                                          \"loFrequency\": 11000, \
                                          \"hiFrequency\": 11000, \
                                          \"diSEqCPort\": \"DiSEqC E\", \
                                          \"satCRNumber\": 0, \
                                          \"enable22KhzTone\": \"xyz\" \
                                        }]"


#define REF_DEVICES_SETTINGS_FTISETUPDONE_VALID_PUT_PAYLOAD_1  "{ \
                                          \"ftiSetupDone\": false\
                                        }"

#define REF_DEVICES_SETTINGS_FTISETUPDONE_VALID_PUT_PAYLOAD_2  "{ \
                                          \"ftiSetupDone\": true\
                                        }"

#define REF_DEVICES_SETTINGS_FTISETUPDONE_INVALID_PUT_PAYLOAD  "{ \
                                          \"ftiSetupDone\": 123\
                                        }"


#define REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_1          "{\
                                                    \"id\":\"dvb://00AC.0007.13F7\",\
                                                    \"position\":1,\"playbackSpeed\":\"1\"\
                                                    }"

#define REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_2          "{\
                                                      \"id\":\"PEL:PVR://64\",\
                                                      \"position\":%s, \"playbackSpeed\":4\
                                                     }"

#define REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_3          "{\"id\":\"PEL:PVR://64\"}"

#define REF_DEVICES_PLAYOUT_MAIN_INVALID_PAYLOAD    "{\"id_\":\"\PEL:PVR://64\"}"

#define REF_DEVICES_PLAYOUT_MAIN_INVALID_PAYLOAD_2          "{\
                                                      \"id\":\"PEL:_VR://64\",\
                                                      \"position\":1\
                                                     }"


#define REF_DEVICES_PLAYOUT_MAIN_VOLUME_PAYLOAD        "{\
                                                    \"mute\": %s,\
                                                    \"volumeLevel\": %s\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_1        "{\
                                                    \"_mute\": false,\
                                                    \"volumeLevel\": 55\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_2        "{\
                                                    \"mute\": hello,\
                                                    \"volumeLevel\": 55\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_3        "{\
                                                    \"mute\": false,\
                                                    \"volumeLevel\": 101\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_4        "{\
                                                    \"mute\": false,\
                                                    \"volumeLevel\": -1\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_PAYLOAD "{\"id\": \"1\",\"kind\": \"main\",\"enabled\": true}"

#define REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_INVALID_PAYLOAD_1       "{\
                                                    \"id\":10,\
                                                    \"kind\": main,\
                                                    \"enabled\": true\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_INVALID_PAYLOAD_2       "{\
                                                    \"id\":1,\
                                                    \"kind\": _main_,\
                                                    \"enabled\": true\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD        "{\
                                                    \"playbackSpeed\": \"%s\"\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_PAYLOAD_1        "{\
                                                    \"playbackSpeeds\": \"2\"\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD        "{\
                                                    \"position\": %s\
                                                  }"

#define REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_PAYLOAD_1        "{\
                                                    \"myposition\": 2\
                                                  }"

#define REF_DEVICES_KEY_PAYLOAD_VALID        "{\
                                                    \"messagetype\": 4,\
                                                    \"down-flag\": 1,\
                                                     \"key\": \"0xE006U\"\
                                                  }"

#define REF_DEVICES_KEY_PAYLOAD_INVALID       "{\
                                                    \"messagetype\": 4,\
                                                    \"down-flag\": 0,\
                                                  }"

#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID     "{ \"videoResolution\":\"%s\",\
                                                                       \"videoOutput\":\"%s\",\
                                                                       \"videoAspectRatio\":\"%s\",\
                                                                       \"videoTvFormat\":\"%s\"}"

#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID_1     "[ \
                                        { \"videoResolution\": \"720p\", \
                                          \"videoOutput\": \"hdmi\", \
                                          \"videoAspectRatio\": \"16x9\", \
                                          \"videoTvFormat\": \"full_screen\" \
                                        },\
                                        { \"videoResolution\": \"720p\", \
                                          \"videoOutput\": \"composite\", \
                                          \"videoAspectRatio\": \"4x3\", \
                                          \"videoTvFormat\": \"letter_box\" \
                                        }]"


#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID_2     "[ \
                                        { \"videoResolution\": \"720p\", \
                                          \"videoOutput\": \"composite\", \
                                          \"videoAspectRatio\": \"4x3\", \
                                          \"videoTvFormat\": \"letter_box\" \
                                        }]"

#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID_3     "[ \
                                        { \"videoResolution\": \"720p\", \
                                          \"videoOutput\": \"hdmi\", \
                                          \"videoAspectRatio\": \"16x9\", \
                                          \"videoTvFormat\": \"full_screen\", \
                                          \"videoRefreshRate\": \"60hz\" \
                                        }]"


#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_1     "{ \"videoResolution\":\"720p\",\
                                                                       \"videoOutput\":\"hdmi\",\
                                                                       \"videoAspectRatio\":\"16x9\",\
                                                                       \"videoTvFormat\":\"full_screen\"}"

#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_2     "[]"

#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_3     "[ \
                                                                        { \"videoResolution\": \"720p\", \
                                                                          \"videoOutput\": \"hdmi\", \
                                                                          \"videoAspectRatio\": \"16x9\", \
                                                                          \"videoTvFormat\": \"full_screen\" \
                                                                        },\
                                                                        { \"videoResolution\": \"720p\", \
                                                                          \"videoOutput\": \"hdmi\", \
                                                                          \"videoAspectRatio\": \"4x3\", \
                                                                          \"videoTvFormat\": \"letter_box\" \
                                                                        }]"

#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_4     "[ \
                                                                        { \"videoResolution\": \"720p\", \
                                                                          \"videoOutput\": \"composite\", \
                                                                          \"videoAspectRatio\": \"16x9\", \
                                                                          \"videoTvFormat\": \"full_screen\" \
                                                                        },\
                                                                        { \"videoResolution\": \"720p\", \
                                                                          \"videoOutput\": \"composite\", \
                                                                          \"videoAspectRatio\": \"4x3\", \
                                                                          \"videoTvFormat\": \"letter_box\" \
                                                                        }]"

#define REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_5     "[ \
                                                                        { \"videoResolution\": \"720p\", \
                                                                        \"videoOutput\": \"hdmi\", \
                                                                        \"videoAspectRatio\": \"4x3\", \
                                                                        \"videoTvFormat\": \"letter_box\", \
                                                                        \"videoRefreshRate\": \"xxx\" \
                                        }]"


#define REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_PAYLOAD_VALID     "{ \"hdmiAudioDelay\":%d,\
                                                                       \"hdmiAudioOutput\":\"%s\",\
                                                                       \"spdifAudioDelay\":%d,\
                                                                       \"spdifAudioOutput\":\"%s\"}"

#define REF_DEVICES_SETTING_DISPLAY_NAME_FORMAT_PAYLOAD_VALID     "{\"displayName\":\"%s\"}"
#define REF_DEVICES_SETTING_DISPLAY_NAME_FORMAT_PAYLOAD_INVALID     "{\"display_Name\":\"%s\"}"

#define REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_VALID_PAYLOAD  "{\"adultFilteringEnabled\":true}"

#define REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_INVALID_PAYLOAD1  "{\"adult_filtering_enabled\":true}"

#define REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_INVALID_PAYLOAD2  "{\"adultFilteringEnabled\":hello}"

#define REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_INVALID_PAYLOAD3  "{ }"

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
#define REF_DEVICES_SETTING_WIFI_OPERATING_STATUS_PAYLOAD_VALID     "{\
                                                    \"wifiInterface\": \"enabled\"\
                                                  }"

#define REF_DEVICES_SETTING_WIFI_OPERATING_STATUS_PAYLOAD_INVALID     "{\
                                                    \"Interface\": \"enabled\"\
                                                  }"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_1   "{ \
                                          \"connectionType\": \"manual\", \
                                          \"ssid\": \"internet\", \
                                          \"encryptionType\": \"none\", \
                                          \"pin\": \"\" \
                                      }"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_2   "{ \
                                          \"connectionType\": \"network\", \
                                          \"ssid\": \"internet\", \
                                          \"encryptionType\": \"none\", \
                                          \"pin\": \"\" \
                                      }"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_3   "{\"connectionType\": \"wps-pin\"}"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_4   "{\"connectionType\": \"wps-pushbutton\"}"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_5   "{ \
                                          \"connectionType\": \"manual\", \
                                          \"ssid\": \"wifi\", \
                                          \"encryptionType\": \"WEP64\", \
                                          \"pin\": \"123456\" \
                                      }"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_6   "{ \
                                          \"connectionType\": \"manual\", \
                                          \"ssid\": \"wifi\", \
                                          \"encryptionType\": \"WEP128\", \
                                          \"pin\": \"12345678901234\" \
                                      }"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_7   "{ \
                                          \"connectionType\": \"manual\", \
                                          \"ssid\": \"wifi\", \
                                          \"encryptionType\": \"WPA\", \
                                          \"pin\": \"12345678901234567890123456789012345678901234567890123456789012345\" \
                                      }"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_8   "{ \
                                          \"connectionType\": \"manual\", \
                                          \"ssid\": \"wifi\", \
                                          \"encryptionType\": \"WPA2\", \
                                          \"pin\": \"12345678901234567890123456789012345678901234567890123456789012345\" \
                                      }"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_PAYLOAD_1   "{ \
                                          \"connectionType\": \"manual\", \
                                          \"encryptionType\": \"none\", \
                                          \"pin\": \"\" \
                                      }"

#define REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_PAYLOAD_2   "{ \
                                          \"connectionType\": \"network\", \
                                          \"ssid\": \"internet\", \
                                          \"encryptionType\": \"none\", \
                                      }"

#define REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_1   "{ \
                                    \"type\": \"LED_SEGMENT\", \
                                    \"displayType\": \"alphaNumeric\", \
                                    \"alignment\": \"left\", \
                                    \"text\": \"PLAY\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_2   "{ \
                                    \"type\": \"LED_SEGMENT\", \
                                    \"displayType\": \"alphaNumeric\", \
                                    \"alignment\": \"left\", \
                                    \"text\": \"C100\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_3   "{ \
                                    \"type\": \"LED_SEGMENT\", \
                                    \"displayType\": \"alphaNumeric\", \
                                    \"alignment\": \"right\", \
                                    \"text\": \"--:--\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_4   "{ \
                                    \"type\": \"LED_SEGMENT\", \
                                    \"displayType\": \"currentTime\", \
                                    \"timeFormat\": \"12Hr\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_5   "{ \
                                    \"type\": \"LED_SEGMENT\", \
                                    \"displayType\": \"blank\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_6   "{ \
                                    \"type\": \"LED\", \
                                    \"displayType\": \"blank\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_7   "{ \
                                    \"type\": \"LED\", \
                                    \"displayType\": \"pulse\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_1   "{ \
                                    \"type\": \"LED_SEGMENT\", \
                                    \"displayType\": \"alphaNumeric\", \
                                    \"alignment\": \"left\", \
                                }"

#define REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_2   "{ \
                                    \"type\": \"LED_SEGMENT\", \
                                    \"displayType\": \"currentTime\", \
                                    \"alignment\": \"left\", \
                                }"

#define REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_3   "{ \
                                    \"type\": \"LED_SEGMENT\", \
                                    \"displayType\": \"alphaNumeric\", \
                                    \"text\": \"--:--\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_4   "{ \
                                    \"type\": \"EED\", \
                                    \"displayType\": \"currentTime\", \
                                    \"timeFormat\": \"12Hr\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_5   "{ \
                                    \"type\": \"LED_SEGMENT\", \
                                    \"displayType\": \"pulse\", \
                                    \"timeFormat\": \"12Hr\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_6   "{ \
                                    \"type\": \"LED\", \
                                    \"displayType\": \"alphaNumeric\", \
                                    \"alignment\": \"left\", \
                                    \"text\": \"C100\" \
                                }"

#define REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_7   "{ \
                                    \"type\": \"LED\", \
                                    \"displayType\": \"currentTime\", \
                                    \"timeFormat\": \"12Hr\" \
                                }"


#define REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_PAYLOAD_3   "{ }"
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */


#ifdef FEATURE_BLUETOOTH
#define REF_DEVICES_SETTINGS_BLUETOOTH_START_SCAN_VALID_URI                "/devices/3132333435363738/settings/network/bluetooth/scan"
#define REF_DEVICES_SETTINGS_BLUETOOTH_START_SCAN_INVALID_URI                "/devices/3132333435363738/settings/network/bluetooth/scann"
#define REF_DEVICES_SETTINGS_BLUETOOTH_CANCEL_SCAN_VALID_URI                "/devices/3132333435363738/settings/network/bluetooth/scan/65535"
#define REF_DEVICES_SETTINGS_BLUETOOTH_CANCEL_SCAN_INVALID_URI                "/devices/3132333435363738/settings/network/bluetooth/scan/1234"
#define REF_DEVICES_SETTINGS_BLUETOOTH_GET_SCAN_STATUS_VALID_URI                "/devices/3132333435363738/settings/network/bluetooth/scan/6555535"
#define REF_DEVICES_SETTINGS_BLUETOOTH_GET_SCAN_STATUS_INVALID_URI                "/devices/3132333435363738/settings/network/bluetooth/scan/65535"
#define REF_DEVICES_SETTINGS_BLUETOOTH_GET_SCANNED_DEVICES_VALID_URI                "/devices/3132333435363738/settings/network/bluetooth/devices"
#define REF_DEVICES_SETTINGS_BLUETOOTH_GET_SCANNED_DEVICES_INVALID_URI                "/devices/3132333435363738/settings/network/bluetooth/adeviceeessssss"
#define REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_VALID_URI                "/devices/3132333435363738/settings/network/bluetooth/pair/A4:C1:38:87:23:3D"
#define REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_INVALID_URI                "/devices/3132333435363738/settings/network/bluetooth/pair/A4:C1:38:87:23:3D:2Q:1Q"
#define REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_PAIRED_DEVICE_VALID_URI                "/devices/3132333435363738/settings/network/bluetooth/connect/A4:C1:38:87:23:3D"
#define REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_PAIRED_DEVICE_INVALID_URI                "/devices/3132333435363738/settings/network/bluetooth/connecccct/A4:C1:38:87:23:3D"
#define REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_VALID_URI                "/devices/3132333435363738/settings/network/bluetooth/connect/A4:C1:38:87:23:3D"
#define REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_INVALID_URI                "/devices/3132333435363738/settings/network/bluetooth/connecccct/A4:C1:38:87:23:3D"
#define REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_DEVICE_VALID_QUERY                             "forgetDevice=true"
#define REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_DEVICE_INVALID_QUERY                             "foooorgetDevice=true"

#endif /*FEATURE_BLUETOOTH */
#ifdef FEATURE_WIFI_AP_SUPPORT

#define REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_VALID_PAYLOAD_1  "{ \
                                    \"operatingStatus\": true}"

#define REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_VALID_PAYLOAD_2  "{ \
                                    \"operatingStatus\": false}"

#define REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_INVALID_PAYLOAD  "{ \
                                    \"operStatus\": true}"

#define REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_VALID_PAYLOAD  "{ \
               \"networkName\": \"Test\", \
               \"password\": \"Test123\", \
               \"frequencyBand\": \"2.4\", \
               \"channel\": 36}"

#define REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_VALID_PAYLOAD1  "{ \
               \"networkName\": \"Test\", \
               \"password\": \"Test123\", \
               \"frequencyBand\": \"5\", \
               \"channel\": 36}"

#define REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD  "{ \
               \"networkNa\": \"Test\", \
               \"password\": \"Test123\", \
               \"frequencyBand\": \"5\", \
               \"channel\": 36}"

#define REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD1  "{ \
               \"password\": \"Test123\", \
               \"frequencyBand\": \"5\"}"

#define REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD2  "{ \
               \"networkName\": \"Test\", \
               \"password\": \"Test123\", \
               \"channel\": 36}"

#define REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD3  "{ \
               \"networkName\": \"Test\", \
               \"password\": \"Test123\", \
               \"frequencyBand\": \"8\", \
               \"channel\":36}"
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#define REF_DEVICES_SETTING_DHCP_SERVER_STATUS_VALID_PAYLOAD  "{ \
               \"status\": \"on\"}"

#define REF_DEVICES_SETTING_DHCP_SERVER_STATUS_VALID_PAYLOAD1  "{ \
               \"status\": \"off\"}"

#define REF_DEVICES_SETTING_DHCP_SERVER_STATUS_INVALID_PAYLOAD  "{ \
               \"status1\": \"off\"}"

#define REF_DEVICES_SETTING_DHCP_SERVER_STATUS_INVALID_PAYLOAD1  "{ \
               \"status\": \"oooonn\"}"

#define REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_PAYLOAD_1   "{ \
                                    \"networkPreference\": \"ethernet\"}"

#define REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_PAYLOAD_2   "{ \
                                    \"networkPreference\": \"wifi\"}"

#define REF_DEVICES_SETTING_NETWORK_PREFERENCE_INVALID_PAYLOAD   "{ \
                                    \"netPreference\": \"wifi\"}"
#endif

#define REF_DEVICES_SETTINGS_DEVICE_MODE_URI            "/devices/3132333435363738/settings/deviceMode"
#define REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_URI    "/devices/3132333435363738/settings/deviceMode123"

#define REF_DEVICES_SETTINGS_DEVICE_MODE_VALID_PAYLOAD_1    "{\"deviceMode\": \"Live\"}"
#define REF_DEVICES_SETTINGS_DEVICE_MODE_VALID_PAYLOAD_2    "{\"deviceMode\": \"PVR\"}"
#define REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_1  "{\"deviceMode\": \"None\"}"
#define REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_2  "{\"Mode\": \"PVR\"}"
#define REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_3  "{}"
#define REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_4  "{\"deviceMode\": 0}"
#define REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_5  "{\"deviceMode\": \"TRUE\"}"

#define REF_DEVICES_ME_SETTINGS_URI                      "/devices/me/settings"
#define REF_DEVICES_ME_SETTINGS_INVALID_URI              "/devices/me/settings123"

#define REF_DEVICES_SETTINGS_SIGNAL_MONITOR_START_URI          "/devices/3132333435363738/settings/signalMonitor"
#define REF_DEVICES_SETTINGS_SIGNAL_MONITOR_START_INVALID_URI  "/devices/3132333435363738/settings/signalMonitor123"
#define REF_DEVICES_SETTINGS_SIGNAL_MONITOR_STOP_URI           "/devices/3132333435363738/settings/signalMonitor/0"
#define REF_DEVICES_SETTINGS_SIGNAL_MONITOR_STOP_INVALID_URI   "/devices/3132333435363738/settings/signalMonitor/19"

#define REF_DEVICES_SETTINGS_SIGNAL_MONITOR_VALID_PAYLOAD   "{ \
                                                    \"id\": \"0\", \
                                                    \"tunerType\": \"satellite\", \
                                                    \"isPluggable\": false \
                                                  }"

#define REF_DEVICES_SETTINGS_SIGNAL_MONITOR_INVALID_PAYLOAD_1   "{ \
                                                    \"id\": \"19\", \
                                                    \"tunerType\": \"satellite\", \
                                                    \"isPluggable\": false \
                                                  }"

#define REF_DEVICES_SETTINGS_SIGNAL_MONITOR_INVALID_PAYLOAD_2   "{ \
                                                    \"id\": \"19\", \
                                                    \"tunerType\": \"satellite\", \
                                                    \"isPluggable\": \"FALSE\" \
                                                  }"

#define REF_DEVICES_SETTINGS_SIGNAL_MONITOR_INVALID_PAYLOAD_3   "{ \
                                                    \"id\": \"19\", \
                                                    \"tunerType\": \"Invalid\", \
                                                    \"isPluggable\": false \
                                                  }"

#define REF_DEVICES_SETTINGS_PVRSETTINGS_GET_VALID_URI                "/devices/3132333435363738/settings/pvrSettings"
#define REF_DEVICES_SETTINGS_PVRSETTINGS_PUT_VALID_URI                "/devices/3132333435363738/settings/pvrSettings"


#define REF_DEVICES_SETTINGS_PVRSETTINGS_VALID_PAYLOAD_1  "{ \
                                                \"startGuardTime\": 180, \
                                                \"endGuardTime\": 120 \
                                                }"

#define REF_DEVICES_SETTINGS_PVRSETTINGS_VALID_PAYLOAD_2  "{ \
                                                \"startGuardTime\": 180 \
                                                }"

#define REF_DEVICES_SETTINGS_PVRSETTINGS_VALID_PAYLOAD_3  "{ \
                                                \"endGuardTime\": 60 \
                                                }"

#define REF_DEVICES_SETTINGS_PVRSETTINGS_INVALID_PAYLOAD_1  "{}"

#define REF_DEVICES_SETTINGS_PVRSETTINGS_INVALID_PAYLOAD_2  "[ \
                                                \"StartGuardTime\": 180, \
                                                \"endGuardTime\": 120 \
                                                ]"


#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_1  "{ \
                                                \"depMode\": [\"dth\", \"ipMDU\"] \
                                                }"

#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_2  "{ \
                                                \"depMode\": [\"dth\"] \
                                                }"

#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_3  "{ \
                                                \"depMode\": [\"ipMDU\"] \
                                                }"

#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_4  "{ \
                                                \"depMode\": [\"iptvUnicast\"] \
                                                }"

#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_1  "{}"

#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_2  "{ \
                                                \"depMode\": [] \
                                                }"

#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_3  "{ \
                                                \"depMode\": [\"dth\", \"ipMDU\", \"iptvUnicast\"] \
                                                }"

#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_5  "{ \
                                                \"depMode\": [\"dth\",\"iptvUnicast\"] \
                                                }"


/*  TODO: Need to add payloads to check reviewbufferdepth and diskMangementMode as part of pvrsettings payload */

#define REF_DEVICES_SETTINGS_STANDBY_SETTINGS_GET_VALID_URI "/devices/3132333435363738/settings/standbySettings"
#define REF_DEVICES_SETTINGS_STANDBY_SETTINGS_PUT_VALID_URI "/devices/3132333435363738/settings/standbySettings"
#define REF_DEVICES_SETTINGS_STANDBY_SETTINGS_VALID_PAYLOAD_1 "{\"enableAutoStandby\": false}"
#define REF_DEVICES_SETTINGS_STANDBY_SETTINGS_VALID_PAYLOAD_2 "{\"enableAutoStandby\": true}"
#define REF_DEVICES_SETTINGS_STANDBY_SETTINGS_INVALID_PAYLOAD_1 "{}"
#define REF_DEVICES_SETTINGS_STANDBY_SETTINGS_INVALID_PAYLOAD_2 "[\"enableAutoStandby\": false]"


#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_GET_VALID_URI                "/devices/3132333435363738/settings/deploymentMode"
#define REF_DEVICES_SETTINGS_DEPLOYMENTMODE_PUT_VALID_URI                "/devices/3132333435363738/settings/deploymentMode"

#define REF_DEVICES_SETTINGS_PBT_SETTINGS_VALID_URI "/devices/3132333435363738/settings/localPVREnableStatus"
#define REF_DEVICES_SETTINGS_PBT_SETTINGS_INVALID_URI "/devices/3132333435363738/settings/localPVREnableStatus123"
#define REF_DEVICES_SETTINGS_PBT_SETTINGS_VALID_PAYLOAD_1 "{\"localPVREnableStatus\": false}"
#define REF_DEVICES_SETTINGS_PBT_SETTINGS_VALID_PAYLOAD_2 "{\"localPVREnableStatus\": true}"
#define REF_DEVICES_SETTINGS_PBT_SETTINGS_INVALID_PAYLOAD_1 "{}"
#define REF_DEVICES_SETTINGS_PBT_SETTINGS_INVALID_PAYLOAD_2 "[\"localPVREnableStatus\": true]"

#define STB_DISPLAY_NAME_VALID                  "MGW"
/* more than 31 characters */
#define STB_DISPLAY_NAME_INVALID                "12345678901234567890123456789012345"

#define INVALID_CONFIG_FILE_CONTENT "\
[REF_CONFIG]\n\
VWS_PORT_NO=4730\n\
VWS_REF_URI_PREFIX=\"/configuration\"\n\
\n\
[VWSS_SP_REF_DEVICES_PLAYOUT]\n\
#valid playback speeds supported by this project,\n\
#these values are a subset of playerSpeed.schema.\n\
#https://github3.cisco.com/spvss-api/client_reference/blob/master/api_definition/workspace/raml/schemas/playerSpeed.schema\n\
#\n\
#max length of this property is 128 bytes.\n\
#Values upto 127th byte will be read, remaining values will be ignored.\n\
SUPPORTED_PLAYBACK_SPEEDS = \":0:1:2:4:8:16:30:1/2:1/4:1/10:-1:-2:-4:-8:-16:-30:-1/2:-1/4:-1/10:1:7:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:1:\"\n\n\
"

static void resetCallbackDefaults();

CU_TestInfo ref_devices_test_suites[] = {
    /*entry point for all tests is "VWSS_SP_Ref_Devices_ProcessRequest"*/
        {"01 - REF DEVICES - COMMON - invalid params", Test_REF_DEVICES_COMMON_INVALID_PARAMS},
        {"02 - REF DEVICES - COMMON - invalid paths", Test_REF_DEVICES_COMMON_INVALID_PATHS},
        {"03 - REF DEVICES - COMMON - invalid HTTP methods", Test_REF_DEVICES_COMMON_INVALID_HTTP_METHODS},
        {"04 - REF DEVICES - DEVICES - /devices", Test_REF_DEVICES_DEVICES},
        {"05 - REF DEVICES - DEVICE_ID - /devices/{deviceId}", Test_REF_DEVICES_DEVICE_ID},
        {"06 - REF DEVICES - PLAYOUT - /devices/{deviceId}/playout/{displaySurface}", Test_REF_DEVICES_PLAYOUT},
        {"07 - REF DEVICES - VOLUME - /devices/{deviceId}/playout/{displaySurface}/volume", Test_REF_DEVICES_VOLUME},
        {"08 - REF DEVICES - SPEED - /devices/{deviceId}/playout/{displaySurface}/speed", Test_REF_DEVICES_SPEED},
        {"09 - REF DEVICES - POSITION - /devices/{deviceId}/playout/{displaySurface}/position", Test_REF_DEVICES_POSITION},
        {"10 - REF DEVICES - PLAYSESSIONS - /devices/{deviceId}/playsessions", Test_REF_DEVICES_PLAYSESSIONS},
        {"11 - REF DEVICES - SESSION_ID - /devices/{deviceId}/playsessions/{sessionId}", Test_REF_DEVICES_SESSION_ID},
        {"12 - REF DEVICES - KEEPALIVE - /devices/{deviceId}/playsessions/{sessionId}/keepAlive", Test_REF_DEVICES_PLAYSESSIONID_KEEPALIVE},
        {"13 - REF DEVICES - APPLICATIONS - /devices/{deviceId}/applications", Test_REF_DEVICES_APPLICATIONS},
        {"14 - REF DEVICES - APPLICATION_ID - /devices/{deviceId}/applications/{applicationId}", Test_REF_DEVICES_APPLICATION_ID},
        {"15 - REF DEVICES - KEY - /devices/{deviceId}/key", Test_REF_DEVICES_KEY},
        {"16 - REF DEVICES - DIALOGUE - /devices/{deviceId}/ui/dialogue", Test_REF_DEVICES_DIALOGUE},
        {"17 - REF DEVICES - SETTINGS - /devices/{deviceId}/settings", Test_REF_DEVICES_SETTINGS},
        {"18 - REF DEVICES - SETTING_NAME FTISETUPDONE - /devices/{deviceId}/settings/ftiSetupDone", Test_REF_DEVICES_SETTING_NAME_FTISETUPDONE},
        {"19 - REF DEVICES - SETTING_NAME LNBs - /devices/{deviceId}/settings/LNBs", Test_REF_DEVICES_SETTING_NAME_LNB},
        {"20 - REF DEVICES - SETTING_NAME_VIDEO_OUTPUT_SETTINGS - /devices/{deviceId}/settings/videoOutputSettings", Test_REF_DEVICES_SETTING_NAME_VIDEO_OUTPUT_SETTINGS},
        {"21 - REF DEVICES - SETTING_NAME DISPLAY_NAME - /devices/{deviceId}/settings/displayName", Test_REF_DEVICES_SETTING_NAME_DISPLAY},
        {"22 - REF DEVICES - SETTING_NAME broadcastNetworks - /devices/{deviceId}/settings/broadcastNetworks", Test_REF_DEVICES_SETTING_NAME_NETWORKS},
        {"23 - REF DEVICES - SETTING_NAME broadcastEntryPoints - /devices/{deviceId}/settings/broadcastNetworks/{networkId}/broadcastEntryPoints", Test_REF_DEVICES_SETTING_NAME_ENTRYPOINTS},
        {"24 - REF DEVICES - SETTING_NAME tuners - /devices/{deviceId}/settings/tuners", Test_REF_DEVICES_SETTING_NAME_TUNERS},
        {"25 - REF DEVICES - SETTING_NAME tuner id - /devices/{deviceId}/settings/tuners/tunerId", Test_REF_DEVICES_SETTING_NAME_TUNER_ID},
        {"26 - REF DEVICES - SETTING_NAME tuneToBroadcastEntryPoint - /devices/{deviceId}/settings/settings/tuneToBroadcastEntryPoint", Test_REF_DEVICES_SETTING_TUNE_TO_ENTRYPOINT},
        {"27 - REF DEVICES - SETTINGS PUT broadcastEntryPoint ID - /devices/{deviceId}/settings/networks/{networkId}/broadcastEntryPoints/{broadcastEntryPointId}", Test_REF_DEVICES_SETTING_SET_ENTRYPOINT_ID},
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
        {"28 - REF DEVICES - WIFI OPERATINGSTATUS /devices/113c7d/settings/network/wifi/operatingStatus", Test_REF_DEVICES_WIFI_OPERATING_STATUS},
        {"29 - REF DEVICES - WIFI ACCESSPOINT /devices/113c7d/settings/network/wifi/accessPoints", Test_REF_DEVICES_WIFI_ACCESS_POINTS},
        {"30 - REF DEVICES - WIFI SCANNING /devices/113c7d/settings/network/wifi/scanning", Test_REF_DEVICES_WIFI_SCANNING},
        {"31 - REF DEVICES - SETTINGS PUT Connect to Wifi AP - /devices/{deviceId}/settings/network/wifi/connection", Test_REF_DEVICES_SETTING_CONNECT_TO_WIFI_AP},
        {"32 - REF DEVICES - SETTINGS DELECT Disconnect from Wifi AP - /devices/{deviceId}/settings/network/wifi/connection (or) wpsRegistration", Test_REF_DEVICES_SETTING_DISCONNECT_FROM_WIFI_AP},
        {"33 - REF DEVICES - SETTINGS GET Wifi Accesspoints List - /devices/{deviceId}/settings/network/wifi/accessPoints", Test_REF_DEVICES_SETTING_GET_NETWORK_WIFI_ACCESSPOINTS},
        {"34 - REF DEVICES - SETTINGS GET Wifi details - /devices/{deviceId}/settings/network/wifi", Test_REF_DEVICES_SETTING_GET_NETWORK_WIFI},
        {"35 - REF DEVICES - SETTINGS GET Current network details - /devices/{deviceId}/settings/network", Test_REF_DEVICES_SETTING_GET_NETWORK},
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
        {"36 - REF DEVICES - SETTINGS  Ethernet - /devices/{deviceId}/settings/network/ethernet", Test_REF_DEVICES_SETTING_NAME_ETHERNET_CONN_INFO},
        {"37 - REF DEVICES - STATUS - /devices/{deviceId}/deviceStatus",Test_REF_DEVICE_STATUS},
        {"38 - REF DEVICES - SETTINGS PUT FTISETUPDONE - /devices/{deviceId}/settings/ftiSetupDone", Test_REF_DEVICES_SETTING_SET_FTISETUPDONE},
        {"39 - REF DEVICES - SETTING_NAME_adultFilteringEnabled - /devices/{deviceId}/settings/adultFilteringEnabled", Test_REF_DEVICES_SETTING_NAME_ADULTFILTERINGENABLED},
        {"40 - REF DEVICES - DEVICES - /devices", Test_REF_DEVICES_DEVICE_QUOTA},
        {"50 - REF DEVICES - SETTING_NAME userBands - /devices/{deviceId}/settings/userBands", Test_REF_DEVICES_SETTING_NAME_USERBAND},
        {"51 - REF DEVICES - SETTING_NAME_AUDIO_OUTPUT_SETTINGS - /devices/{deviceId}/settings/audioOutputSettings", Test_REF_DEVICES_SETTING_NAME_AUDIO_OUTPUT_SETTINGS},
        {"52 - REF DEVICES - DEVICES - /devices/{deviceId}/playout/{displaySurface}/audioTrackChange", Test_REF_DEVICES_AUDIOTRACK_CHANGE},
        {"53 - REF DEVICES - SETTING_NETWORK_PREFERENCE - /devices/{deviceId}/settings/network/preference", Test_REF_DEVICES_SETTING_NETWORK_PREFERENCE},
        {"54 - REF DEVICES - Get Active LNB Mode - /devices/{deviceId}/settings/activeLNBMode", Test_REF_DEVICES_SETTING_ACTIVE_LNB_MODE},
        {"55 - REF DEVICES - PUT device mode - /devices/{deviceId}/settings/deviceMode", Test_REF_DEVICES_SETTING_DEVICE_MODE},
#ifdef FEATURE_BMAIL
        {"56 - REF DEVICES - Get Bmail data - /devices/{deviceId}/BmailMessages", Test_REF_DEVICES_BMAILMESSAGES_GET},
        {"57 - REF DEVICES - Update Bmail data - /devices/{deviceId}/BmailMessages/{bmaiid}", Test_REF_DEVICES_BMAILMESSAGES_UPDATE_BMAIL_ID},
        {"58 - REF DEVICES - Delete Bmail with ID - /devices/{deviceId}/BmailMessages/{bmaiid}", Test_REF_DEVICES_BMAILMESSAGES_DELETE_BMAIL_ID},
#endif
        {"59 - REF DEVICES - SETTINGS - /devices/me/settings", Test_REF_DEVICES_ME_SETTINGS},
        {"60 - REF DEVICES - SETTING_NAME - /devices/{deviceId}/settings/signalMonitor", Test_REF_DEVICES_SETTINGS_SIGNAL_MONITOR},
        {"61 - REF DEVICES - SETTINGS_NAME - /devices/me/settings", Test_REF_DEVICES_ME_SETTINGS_FRONTPANEL},
        {"62 - REF DEVICES - SETTINGS_NAME - /devices/{deviceId}/settings/pvrSettings", Test_REF_DEVICES_SETTING_NAME_PVR_SETTINGS},
        {"63 - REF DEVICES - SETTINGS_NAME - /devices/{deviceId}/settings/standbySettings", Test_REF_DEVICES_SETTING_NAME_STANDBY_SETTINGS},
#ifdef FEATURE_BLUETOOTH
        {"64 - REF DEVICES - BLUETOOTH SCAN - /devices/{deviceId}/settings/network/bluetooth/scan", Test_REF_DEVICES_BLUETOOTH_START_SCAN},
        {"65 - REF DEVICES - BLUETOOTH CANCEL SCAN - /devices/{deviceId}/settings/network/bluetooth/scan/65535", Test_REF_DEVICES_BLUETOOTH_CANCEL_SCAN},
        {"66 - REF DEVICES - BLUETOOTH DEVICE LIST - /devices/{deviceId}/settings/network/bluetooth/scan/devices", Test_REF_DEVICES_BLUETOOTH_DEVICE_LIST},
        {"67 - REF DEVICES - BLUETOOTH PAIR - /devices/{deviceId}/settings/network/bluetooth/pair/{id}", Test_REF_DEVICES_BLUETOOTH_PAIR_DEVICE},
        {"68 - REF DEVICES - BLUETOOTH CANCEL PAIR- /devices/{deviceId}/settings/network/bluetooth/pair/{id}", Test_REF_DEVICES_BLUETOOTH_CANCEL_PAIRING},
        {"69 - REF DEVICES - BLUETOOTHREMOVE DEVICE - /devices/{deviceId}/settings/network/bluetooth/connect/{id}?forgetDevice=true", Test_REF_DEVICES_BLUETOOTH_REMOVE_CONNECTED_DEVICE},
        {"70 - REF DEVICES - BLUETOOTHCONNECT DEVICE - /devices/{deviceId}/settings/network/bluetooth/connect/{id}", Test_REF_DEVICES_BLUETOOTH_CONNECT_DEVICE},
        {"71 - REF DEVICES - BLUETOOTHDISCONNECT DEVICE - /devices/{deviceId}/settings/network/bluetooth/connect/{id}", Test_REF_DEVICES_BLUETOOTH_DISCONNECT_DEVICE},
#endif
#ifdef FEATURE_WIFI_AP_SUPPORT
        {"70 - REF DEVICES - SETTING_WIFI_GWACCESSPOINT_OPSTATUS - /devices/{deviceId}/settings/network/wifiGWAccessPoint/operatingStatus", Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS},
        {"71 - REF DEVICES - SETTING_WIFI_GWACCESSPOINT_CONFIG - /devices/{deviceId}/settings/network/wifiGWAccessPoint/configuration", Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAMS},
        {"72 - REF DEVICES - SETTING_WIFI_GWACCESSPOINT_OPSTATUS - /devices/{deviceId}/settings/network/wifiGWAccessPoint/operatingStatus", Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_PUT},
        {"73 - REF DEVICES - SETTING_WIFI_GWACCESSPOINT_CONFIG - /devices/{deviceId}/settings/network/wifiGWAccessPoint/configuration", Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAMS_PUT},
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        {"74 - REF DEVICES - SETTING_NETWORK_PREFERENCE_PUT - /devices/{deviceId}/settings/network/preference", Test_REF_DEVICES_SETTING_NETWORK_PREFERENCE_PUT},
        {"75 - REF DEVICES - SETTING_DHCP_SERVER - /devices/{deviceId}/settings/network/dhcpServer", Test_REF_DEVICES_SETTING_DHCPSERVER},
        {"76 - REF DEVICES - SETTING_DHCP_SERVER_PUT - /devices/{deviceId}/settings/network/dhcpServer", Test_REF_DEVICES_SETTING_DHCPSERVER_PUT},
#endif
        {"77 - REF DEVICES - DEVICE_QUOTA - /devices/{deviceId}/deviceQuota",Test_REF_DEVICE_QUOTA},
        {"78 - REF DEVICES - LOCAL_PVR_ENABLE_STATUS_SETTINGS - /devices/{deviceId}/settings/localPVREnableStatus",Test_REF_DEVICE_SETTING_LOCAL_PVR_ENABLE_STATUS},
        {"79- REF DEVICES - DEVICE_DEPLOYMENT_MODE - /devices/{deviceId}/settings/deploymentMode",Test_REF_DEVICES_SETTING_NAME_DEPLOYMENT_MODE},
        CU_TEST_INFO_NULL
};

static bool isCallbackCalled = false;
static int *user_test_data;
static int http_status_code;
static char mydata[50] = "MyData";
/* Refer VWS_JSON_BUFFER_TRUNK_SIZE*/
static char f_SPCallback_respBuffer[16384u*2]={0};

static ULONG f_OSQEasyPost_event = 0U;
static UBYTE f_OSQEasyPost_payload_size = 0U;
static REMOTE_ACTION_PAYLOAD f_OSQEasyPost_payload_volumeLevel = {0};
static REMOTE_ACTION_PAYLOAD f_OSQEasyPost_payload_mute = {0};
static REMOTE_ACTION_PAYLOAD f_OSQEasyPost_payload_speed = {0};
static REMOTE_ACTION_PAYLOAD f_OSQEasyPost_payload_position = {0};
static REMOTE_ACTION_PAYLOAD f_OSQEasyPost_payload_start = {0};
static char                  f_supported_playback_speeds[VWS_CFG_MAX_STRING_LEN] = {0};
static SYSTEM_STATUS         f_FillSupportedSpeeds_status = 0;

static void FillSupportedSpeeds();

static void SPCallback( void *userData,
                        uint32_t httpCode,
                        int32_t respSize,
                        const char* contentType,
                        bool completed,
                        const char *additionalHeader,
                        const char *respBuffer,
                        uint32_t respBufferSize,
                        bool redirect)
{
    isCallbackCalled = true;
    user_test_data = (int *)userData;
    http_status_code = httpCode;
    TEST_PRINT(("SPCallback http sts [%d]\n respBuffer\n#####\n%s\n#####\n",httpCode,respBuffer));
    if(respBuffer)
    {
        /* Append the data received in multi-part */
        strcat(f_SPCallback_respBuffer , respBuffer);
        TEST_PRINT(("SPCallback Resp Buffer : %s \n",f_SPCallback_respBuffer));
    }
}

OS_STATUS OSQEasyPost_PassThrough (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
    REMOTE_ACTION_PAYLOAD * rPayload = NULL;
 TEST_PRINT(("OSQEasyPost_PassThrough event[0x%x]payload_size[%d], payload[0x%x]\n",msg_ev,payload_size,payload));
 f_OSQEasyPost_event = msg_ev;
 f_OSQEasyPost_payload_size = payload_size;
 if(payload )
 {
    rPayload = *((REMOTE_ACTION_PAYLOAD **)payload);
    TEST_PRINT(("action_type [0x%x], value [%d]\n",rPayload->action_type,rPayload->data.value));
    if(REMOTE_ACTION_SET_AUDIO_VOLUME == rPayload->action_type){
        memcpy(&f_OSQEasyPost_payload_volumeLevel,rPayload,sizeof(REMOTE_ACTION_PAYLOAD));
    } else if(REMOTE_ACTION_SET_AUDIO_STATUS == rPayload->action_type){
        memcpy(&f_OSQEasyPost_payload_mute,rPayload,sizeof(REMOTE_ACTION_PAYLOAD));
    } else if(REMOTE_ACTION_STREAMPLAYER_SET_SPEED == rPayload->action_type){
        memcpy(&f_OSQEasyPost_payload_speed,rPayload,sizeof(REMOTE_ACTION_PAYLOAD));
    } else if(REMOTE_ACTION_STREAMPLAYER_SET_POSITION == rPayload->action_type){
        memcpy(&f_OSQEasyPost_payload_position,rPayload,sizeof(REMOTE_ACTION_PAYLOAD));
    } else if(REMOTE_ACTION_STREAMPLAYER_PLAY_START == rPayload->action_type){
        memcpy(&f_OSQEasyPost_payload_start,rPayload,sizeof(REMOTE_ACTION_PAYLOAD));
    }
    APIFree(rPayload);
    rPayload = NULL;
 }
 return 0;
}

static void resetCallbackDefaults()
{
    isCallbackCalled = false;
    user_test_data = NULL;
    http_status_code = 0;
    memset(f_SPCallback_respBuffer, 0, sizeof(f_SPCallback_respBuffer));
}

static void resetOSQEasyPost_PassThroughValues()
{
    f_OSQEasyPost_event = 0;
    f_OSQEasyPost_payload_size = 0;
    memset(&f_OSQEasyPost_payload_volumeLevel,0,sizeof(REMOTE_ACTION_PAYLOAD));
    memset(&f_OSQEasyPost_payload_mute,0,sizeof(REMOTE_ACTION_PAYLOAD));
    memset(&f_OSQEasyPost_payload_speed,0,sizeof(REMOTE_ACTION_PAYLOAD));
    memset(&f_OSQEasyPost_payload_position,0,sizeof(REMOTE_ACTION_PAYLOAD));
    memset(&f_OSQEasyPost_payload_start,0,sizeof(REMOTE_ACTION_PAYLOAD));
}

static int init_ref_devices_test_suite()
{
    STATUS status = OK;
    ULONG n_bytes = strlen( "12345678");
    UBYTE id[25]  = "12345678";
    registerOSQEasyPost_Stub_PushThrough(OSQEasyPost_PassThrough);
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();
    Mock_ReSet_All_Engine_Api_Return_Values();
    VWSS_Util_Reset_Cached_DeviceId();
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_STATUS,&status);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_NUM_BYTES,&n_bytes);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_CHIP_ID,&id);
    f_supported_playback_speeds[0] = '\0';
    FillSupportedSpeeds();
    return 0;
}

static int clean_ref_devices_test_suite()
{
    registerOSQEasyPost_Stub_PushThrough(NULL);
    Mock_ReSet_All_Engine_Api_Return_Values();
    VWSS_Util_Reset_Cached_DeviceId();
    return 0;
}

CU_SuiteInfo * get_ref_devices_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[ REF Devices: Basic]", init_ref_devices_test_suite, clean_ref_devices_test_suite, ref_devices_test_suites};
    return &this_suit_info;
}

/*invalid request parameters*/
void Test_REF_DEVICES_COMMON_INVALID_PARAMS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_PLAYOUT_MAIN_URI,
                                               strlen(REF_DEVICES_PLAYOUT_MAIN_URI),
                                                REF_DEVICES_QUERY_PARAM, strlen(REF_DEVICES_QUERY_PARAM),
                                                REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_1,
                                                strlen(REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_1),
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;
    char  tmp_payload [350] = {0};
    /* null params */
    api_status = VWSS_SP_Ref_Devices_ProcessRequest(NULL);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null callback */
    test_param = request_params;
    test_param.response_callback = NULL;
    api_status = VWSS_SP_Ref_Devices_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();


    /* null method */
    test_param = request_params;
    memset(test_param.method, 0, 16);
    api_status = VWSS_SP_Ref_Devices_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();


    /* null path */
    test_param = request_params;
    test_param.path = NULL;
    api_status = VWSS_SP_Ref_Devices_ProcessRequest(&test_param);
    CU_ASSERT_EQUAL(api_status,VWSS_API_STATUS_INVALID_PARAMETER);
    TEST_PRINT(("[%d]\n",api_status));
    resetCallbackDefaults();

    /* null query */
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    test_param.query = NULL;
    test_param.query_length = 0;
    test_param.payload= NULL;
    test_param.payload_length = 0;
    test_param.path = REF_DEVICES_PLAYSESSIONS_URI;
    test_param.path_length= strlen(REF_DEVICES_PLAYSESSIONS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* NULL payload - video output settings */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.query = NULL;
    test_param.query_length = 0;
    test_param.payload= NULL;
    test_param.payload_length = 0;
    test_param.path = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI;
    test_param.path_length= strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* invalid video output settings payload 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.query = NULL;
    test_param.query_length = 0;
    sprintf(tmp_payload, REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID, "1080_invalid", "hdmi_invalid", "4x3_invalid", "letter_box_invalid");
    test_param.payload= tmp_payload;
    test_param.payload_length = strlen(tmp_payload);
    test_param.path = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI;
    test_param.path_length= strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();


       /* NULL payload - audio output settings */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.query = NULL;
    test_param.query_length = 0;
    test_param.payload= NULL;
    test_param.payload_length = 0;
    test_param.path = REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_URI;
    test_param.path_length= strlen(REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* invalid Audio output settings payload 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.query = NULL;
    test_param.query_length = 0;
    sprintf(tmp_payload, REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_PAYLOAD_VALID, 40, "dolby_invalid", 60, "dolby_invalid");
    test_param.payload= tmp_payload;
    test_param.payload_length = strlen(tmp_payload);
    test_param.path = REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_URI;
    test_param.path_length= strlen(REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_COMMON_INVALID_PATHS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_PLAYOUT_MAIN_URI,
                                               strlen(REF_DEVICES_PLAYOUT_MAIN_URI),
                                                NULL, 0,
                                                REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_1,
                                                strlen(REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_1),
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    char volumePayload [255] = {0};
    char  tmp_payload [350] = {0};

    sprintf(volumePayload,REF_DEVICES_PLAYOUT_MAIN_VOLUME_PAYLOAD,"false","40");

    /*invalid path playout - 1*/
    test_param = request_params;
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_URI_INVALID_1;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_URI_INVALID_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /*invalid path playout - 2*/
    test_param = request_params;
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_URI_INVALID_2;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_URI_INVALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /*invalid path volume - 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_URI);
    test_param.payload = volumePayload;
    test_param.payload_length = strlen(volumePayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*invalid path voluem - 2*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_URI_2);
    test_param.payload = volumePayload;
    test_param.payload_length = strlen(volumePayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*invalid path volume - 3*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_URI_3;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_URI_3);
    test_param.payload = volumePayload;
    test_param.payload_length = strlen(volumePayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*invalid path devices - 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.path = REF_DEVICES_URI_INVALID;
    test_param.path_length = strlen(REF_DEVICES_URI_INVALID);
    test_param.payload = NULL;
    test_param.payload_length= 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();


/*invalid path speed - 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_1;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_1);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

/*invalid path speed - 2*/
    test_param = request_params;
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

/*invalid path position - 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_1;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_1);
    test_param.payload = NULL;
    test_param.payload_length= 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*invalid path position - 2*/
    test_param = request_params;
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*invalid path UI - 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.path = REF_DEVICES_DIALOGUE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_DIALOGUE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*invalid path Play Session - 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    test_param.path = REF_DEVICES_PLAYSESSIONS_URI_INVALID;
    test_param.path_length = strlen(REF_DEVICES_PLAYSESSIONS_URI_INVALID);
    test_param.payload = NULL;
    test_param.payload_length= 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*Invalid path for key*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_KEY_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_KEY_INVALID_URI);
    test_param.payload = REF_DEVICES_KEY_PAYLOAD_VALID;
    test_param.payload_length= strlen(REF_DEVICES_KEY_PAYLOAD_VALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* invalid video resolution path*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.query = NULL;
    test_param.query_length = 0;
    sprintf(tmp_payload, REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID, "720p", "hdmi", "4x3", "letter_box");
    test_param.payload= tmp_payload;
    test_param.payload_length = strlen(tmp_payload);
    test_param.path = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_INVALID_URI;
    test_param.path_length= strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();


        /* invalid video resolution path*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.query = NULL;
    test_param.query_length = 0;
    sprintf(tmp_payload, REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_PAYLOAD_VALID, 40, "dolby", 60, "dolby");
    test_param.payload= tmp_payload;
    test_param.payload_length = strlen(tmp_payload);
    test_param.path = REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_INVALID_URI;
    test_param.path_length= strlen(REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_COMMON_INVALID_HTTP_METHODS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_PLAYOUT_MAIN_URI,
                                               strlen(REF_DEVICES_PLAYOUT_MAIN_URI),
                                                NULL, 0,
                                                REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_1,
                                                strlen(REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_1),
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    char  tmp_payload[255] = {0};
    /* post*/
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* delete*/
    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();


    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    test_param.path = REF_DEVICES_URI;
    test_param.path_length = strlen(REF_DEVICES_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*special case for '/devices' uri*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_URI;
    test_param.path_length = strlen(REF_DEVICES_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*special case for '/Playsession' uri*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYSESSIONS_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYSESSIONS_URI);
    test_param.query= REF_DEVICES_QUERY_PARAM;
    test_param.query_length= strlen(REF_DEVICES_QUERY_PARAM);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*special case for '/Playsession/sessionId' uri*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYSESSIONS_SESSIONID_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYSESSIONS_SESSIONID_URI);
    test_param.query= REF_DEVICES_QUERY_PARAM;
    test_param.query_length= strlen(REF_DEVICES_QUERY_PARAM);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);

    /*special case for '/devices/key' uri*/
    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    test_param.path = REF_DEVICES_KEY_URI;
    test_param.path_length = strlen(REF_DEVICES_KEY_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* invalid video resolution method*/
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    test_param.query = NULL;
    test_param.query_length = 0;
    sprintf(tmp_payload, REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID, "720p", "hdmi", "4x3", "letter_box");
    test_param.payload= tmp_payload;
    test_param.payload_length = strlen(tmp_payload);
    test_param.path = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI;
    test_param.path_length= strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();


        /* invalid Audio output params*/
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    test_param.query = NULL;
    test_param.query_length = 0;
    sprintf(tmp_payload, REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_PAYLOAD_VALID, 20, "dolby", 40, "pcm");
    test_param.payload= tmp_payload;
    test_param.payload_length = strlen(tmp_payload);
    test_param.path = REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_URI;
    test_param.path_length= strlen(REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* invalid device status methods */
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    test_param.path = REF_DEVICES_STATUS_URI;
    test_param.path_length = strlen(REF_DEVICES_STATUS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    test_param.path = REF_DEVICES_STATUS_URI;
    test_param.path_length = strlen(REF_DEVICES_STATUS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    sprintf(test_param.method,"%s","PATCH");
    test_param.path = REF_DEVICES_STATUS_URI;
    test_param.path_length = strlen(REF_DEVICES_STATUS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_PLAYOUT(void)
{
    /**
    * (PUT) STREAM_TYPE_LIVE:
    *- can start playback.

    * (PUT) STREAM_TYPE_PLAYBACK:
    *- can start playback
    *- can set position
    *
    * (GET):
    *-can get complete playout.schema members.
    */

    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_PLAYOUT_MAIN_URI,
                                               strlen(REF_DEVICES_PLAYOUT_MAIN_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS     test_param = {{0}};
    LOCATOR                    lps_locator = {0};
    STATUS                     lps_status = OK;
    XSTATUS                    eng_valid_xtv_program_status = XSTATUS_OK;
    char                       playoutPayload [255] = {0};
    STREAM_TYPE                streamType = STREAM_TYPE_NONE;
    SYSTEM_STATUS              dp_ciex_status = DP_API_STATUS_OK;
    ULONG                      loc_type = LOCATOR_TYPE_UNKNOWN;
    SYSTEMUTIL_CTX_Context     sysutil_ctx = {0};
    SYSTEM_STATUS              dp_cProp_status = DP_API_STATUS_OK;
    DBP_CONTENT_REQUEST_RESULT dp_cReqRes = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_RESULT         dp_cRes    = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_RES_PROP_VALUE dp_c_ResProp = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    ULONG                      dp_c_ResProp_int = 0 ;
    SYSTEM_STATUS              dp_eventId_status = DP_API_STATUS_OK;
    STATUS                     core_getTime_status = OK;

    dp_cReqRes.result          = &dp_cRes;
    dp_cRes.content_res_props  = &dp_c_ResProp;
    dp_c_ResProp.integer_value = &dp_c_ResProp_int;

    CU_ASSERT_TRUE_FATAL(SYSTEM_STATUS_IS_OK(VWS_ctxGet(&sysutil_ctx)));
    /* passing with invalid payload*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_INVALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_INVALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /*put*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_1);

    lps_locator.loc_type = LOCATOR_TYPE_DVB_EVENT;
    lps_status = OK;
    eng_valid_xtv_program_status = XSTATUS_ERROR;

    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_LOCATOR, &lps_locator);
    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_STATUS, &lps_status);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIXTVEIMISVALIDXTVPROGRAMID_STATUS, &eng_valid_xtv_program_status);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]\n",http_status_code));
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_start.action_type,REMOTE_ACTION_STREAMPLAYER_PLAY_START);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_start.data.remote_play_params.stream_type,STREAM_TYPE_LIVE);
    }
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    sprintf(playoutPayload,REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_2,"1");
    test_param.payload = playoutPayload;
    test_param.payload_length = strlen(playoutPayload);

    lps_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
    lps_status = OK;
    eng_valid_xtv_program_status = XSTATUS_OK;

    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_LOCATOR, &lps_locator);
    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_STATUS, &lps_status);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIXTVEIMISVALIDXTVPROGRAMID_STATUS, &eng_valid_xtv_program_status);
    dp_cProp_status = DP_API_STATUS_OK;
    dp_c_ResProp_int = 15000;
    Mock_Set_DP_Return_Value(VWS_MOCK_DP_DBP_GETCONTENTPROPERTIES_EX_STATUS,&dp_cProp_status);
    Mock_Set_DP_Return_Value(VWS_MOCK_DP_DBP_GETCONTENTPROPERTIES_EX_RESULT,&dp_cReqRes);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,400);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_start.action_type,REMOTE_ACTION_STREAMPLAYER_PLAY_START);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_start.data.remote_play_params.stream_type,STREAM_TYPE_PLAYBACK);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_start.data.remote_play_params.playback_config.position,1000);
    }
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put - unknown id - 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.payload=REF_DEVICES_PLAYOUT_MAIN_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_INVALID_PAYLOAD_2);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put - unknown id - 2*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    sprintf(playoutPayload,REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_2,"1");
    test_param.payload = playoutPayload;
    test_param.payload_length = strlen(playoutPayload);

    lps_status = OK;
    lps_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
    eng_valid_xtv_program_status = XSTATUS_ERROR;
    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_STATUS, &lps_status);
    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_LOCATOR, &lps_locator);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIXTVEIMISVALIDXTVPROGRAMID_STATUS, &eng_valid_xtv_program_status);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put - engine api returns error*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    sprintf(playoutPayload,REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_2,"1");
    test_param.payload = playoutPayload;
    test_param.payload_length = strlen(playoutPayload);

    lps_status = ERROR;
    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_STATUS, &lps_status);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put - valid payload -- only ID in payload*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.payload=REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_3);

    lps_status = OK;
    lps_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
    eng_valid_xtv_program_status = XSTATUS_OK;

    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_STATUS, &lps_status);
    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_LOCATOR, &lps_locator);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIXTVEIMISVALIDXTVPROGRAMID_STATUS, &eng_valid_xtv_program_status);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,400);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_start.action_type,REMOTE_ACTION_STREAMPLAYER_PLAY_START);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_start.data.remote_play_params.stream_type,STREAM_TYPE_PLAYBACK);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_start.data.remote_play_params.playback_config.position,0);
    }
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put - negative position*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    sprintf(playoutPayload,REF_DEVICES_PLAYOUT_MAIN_PAYLOAD_2,"-5");
    test_param.payload = playoutPayload;
    test_param.payload_length = strlen(playoutPayload);

    lps_status = OK;
    lps_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
    eng_valid_xtv_program_status = XSTATUS_OK;

    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_STATUS, &lps_status);
    Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_LOCATOR, &lps_locator);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIXTVEIMISVALIDXTVPROGRAMID_STATUS, &eng_valid_xtv_program_status);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*get -- live [requires {id,links,playerState,volumeState}]*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = NULL;
    test_param.payload_length = NULL;

    streamType = STREAM_TYPE_LIVE;
    loc_type = LOCATOR_TYPE_DVB_REF_SERVICE;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE, &streamType);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERLOCATOREX_LOC_TYPE, &loc_type);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    if(200 ==http_status_code)
    {
        SYSTEMUTIL_JSON_Item json = SYSTEMUTIL_JSON_Parse(f_SPCallback_respBuffer,sysutil_ctx);
        CU_ASSERT_PTR_NOT_NULL(json);
        if(json)
        {/*can also check for the presence of mandatory properties here. TODO later.*/
            SYSTEMUTIL_JSON_Item_Delete(json);
        }
    }
    resetCallbackDefaults();

    /*get -- live [no data]*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = NULL;
    test_param.payload_length = NULL;

    streamType = STREAM_TYPE_LIVE;
    loc_type = LOCATOR_TYPE_DVB_REF_SERVICE;
    dp_ciex_status = DP_API_STATUS_NO_DATA;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE, &streamType);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERLOCATOREX_LOC_TYPE, &loc_type);
    Mock_Set_DP_Return_Value(VWS_MOCK_DP_DPA_JSON_REF_GETCONTENTINSTANCESEX_STATUS,&dp_ciex_status);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    if(200 ==http_status_code)
    {
        SYSTEMUTIL_JSON_Item json = SYSTEMUTIL_JSON_Parse(f_SPCallback_respBuffer,sysutil_ctx);
        CU_ASSERT_PTR_NOT_NULL(json);
        if(json)
        {/*can also check for the presence of mandatory properties here. TODO later.*/
            char * json_val = SYSTEMUTIL_JSON_Print(json,sysutil_ctx);
            char * json_val_unformatted = SYSTEMUTIL_JSON_PrintUnformatted(json,sysutil_ctx);
            TEST_PRINT(("json value:\n[%s]\n",json_val));
            TEST_PRINT(("\njson value unformatted:\n[%s]\n",json_val_unformatted));
            SYSTEMUTIL_JSON_Item_Delete(json);
        }
    }
    resetCallbackDefaults();
    dp_ciex_status = DP_API_STATUS_OK;
    Mock_Set_DP_Return_Value(VWS_MOCK_DP_DPA_JSON_REF_GETCONTENTINSTANCESEX_STATUS,&dp_ciex_status);

    /*get -- recorded [requires {id,links,playerState,volumeState}]*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = NULL;
    test_param.payload_length = NULL;

    streamType = STREAM_TYPE_PLAYBACK;
    loc_type = LOCATOR_TYPE_XTV_EVENT;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE, &streamType);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERLOCATOREX_LOC_TYPE, &loc_type);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    if(200 ==http_status_code)
    {
        SYSTEMUTIL_JSON_Item json = SYSTEMUTIL_JSON_Parse(f_SPCallback_respBuffer,sysutil_ctx);
        CU_ASSERT_PTR_NOT_NULL(json);
        if(json)
        {/*can also check for the presence of mandatory properties here. TODO later.*/
            SYSTEMUTIL_JSON_Item_Delete(json);
        }
    }
    resetCallbackDefaults();

    /*get -- recorded - contentinstance not available -200*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = NULL;
    test_param.payload_length = NULL;

    streamType = STREAM_TYPE_PLAYBACK;
    dp_ciex_status = DP_API_STATUS_NO_DATA;
    loc_type = LOCATOR_TYPE_XTV_EVENT;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE, &streamType);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERLOCATOREX_LOC_TYPE, &loc_type);
    Mock_Set_DP_Return_Value(VWS_MOCK_DP_DPA_JSON_REF_GETCONTENTINSTANCESEX_STATUS,&dp_ciex_status);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    if(200 ==http_status_code)
    {
        SYSTEMUTIL_JSON_Item json = SYSTEMUTIL_JSON_Parse(f_SPCallback_respBuffer,sysutil_ctx);
        CU_ASSERT_PTR_NOT_NULL(json);
        if(json)
        {/*can also check for the presence of mandatory properties here. TODO later.*/
            SYSTEMUTIL_JSON_Item_Delete(json);
        }
    }
    resetCallbackDefaults();

    /*get -- recorded - contentinstance api error- 500*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = NULL;
    test_param.payload_length = NULL;

    streamType = STREAM_TYPE_PLAYBACK;
    dp_ciex_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    loc_type = LOCATOR_TYPE_XTV_EVENT;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE, &streamType);
    Mock_Set_DP_Return_Value(VWS_MOCK_DP_DPA_JSON_REF_GETCONTENTINSTANCESEX_STATUS,&dp_ciex_status);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERLOCATOREX_LOC_TYPE, &loc_type);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*get -- live -- GetCurrentTime failed*/
    /*moved to data provider*/
    /*test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = NULL;
    test_param.payload_length = NULL;

    streamType = STREAM_TYPE_LIVE;
    loc_type = LOCATOR_TYPE_DVB_EVENT;
    dp_eventId_status = DP_API_STATUS_OK;
    core_getTime_status = ERROR;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE, &streamType);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERLOCATOREX_LOC_TYPE, &loc_type);
    Mock_Set_DP_Return_Value(VWS_MOCK_DP_DPPEVENT_API_GETEVENTIDFROMSTARTTIMESERVREF_STATUS, &dp_eventId_status);
    Mock_Set_CORE_Return_Value(VWS_MOCK_CORE_APIGETUTCNDSCURRENTTIME_STATUS, &core_getTime_status);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();*/

    /*get -- live -- DPPEvent_API_GetEventIDFromStartTimeServRef failed*/
    /*moved to data provider*/
    /*test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = NULL;
    test_param.payload_length = NULL;

    streamType = STREAM_TYPE_LIVE;
    loc_type = LOCATOR_TYPE_DVB_EVENT;
    dp_eventId_status = DP_API_STATUS_NOT_OK;
    core_getTime_status = OK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE, &streamType);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERLOCATOREX_LOC_TYPE, &loc_type);
    Mock_Set_DP_Return_Value(VWS_MOCK_DP_DPPEVENT_API_GETEVENTIDFROMSTARTTIMESERVREF_STATUS, &dp_eventId_status);
    Mock_Set_CORE_Return_Value(VWS_MOCK_CORE_APIGETUTCNDSCURRENTTIME_STATUS, &core_getTime_status);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();*/

/*free the system util context*/
    VWS_ctxRelease();
/* re-set status values*/
    dp_eventId_status = DP_API_STATUS_OK;
    core_getTime_status = OK;
    Mock_Set_DP_Return_Value(VWS_MOCK_DP_DPPEVENT_API_GETEVENTIDFROMSTARTTIMESERVREF_STATUS, &dp_eventId_status);
    Mock_Set_CORE_Return_Value(VWS_MOCK_CORE_APIGETUTCNDSCURRENTTIME_STATUS, &core_getTime_status);
}

void Test_REF_DEVICES_VOLUME(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI,
                                               strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    char volumePayload [255] = {0};

    /*put volueme state*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put volueme : invalid payload 2*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put volueme : invalid payload 3*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,400);
#else
    CU_ASSERT_EQUAL(http_status_code, 400);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put volueme : invalid payload 4*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_4;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_INVALID_PAYLOAD_4);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,400);
#else
    CU_ASSERT_EQUAL(http_status_code, 400);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*get volumestate info*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI);
    test_param.payload = NULL;
    test_param.payload_length = 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_STRING_EQUAL(f_SPCallback_respBuffer,"{\"mute\":false,\"volumeLevel\":60}");
    }
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put volueme level - 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI);
    sprintf(volumePayload,REF_DEVICES_PLAYOUT_MAIN_VOLUME_PAYLOAD,"false","40");
    test_param.payload = volumePayload;
    test_param.payload_length = strlen(volumePayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code, 200);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_VOLUME);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_volumeLevel.action_type,REMOTE_ACTION_SET_AUDIO_VOLUME);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_volumeLevel.data.value,40);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_mute.action_type,REMOTE_ACTION_SET_AUDIO_STATUS);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_mute.data.enable,TRUE);
    }
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put volueme level - 2 */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI);
    sprintf(volumePayload,REF_DEVICES_PLAYOUT_MAIN_VOLUME_PAYLOAD,"true","55");
    test_param.payload = volumePayload;
    test_param.payload_length = strlen(volumePayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code, 200);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        /*(this is the current expectation, 'volumeLevel' has higher precidence over 'mute')*/
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_VOLUME);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_volumeLevel.action_type,REMOTE_ACTION_SET_AUDIO_VOLUME);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_volumeLevel.data.value,55);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_mute.action_type,REMOTE_ACTION_SET_AUDIO_STATUS);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_mute.data.enable,FALSE);
    }
#endif

    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put volueme state*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_VOLUME_URI);
    sprintf(volumePayload,REF_DEVICES_PLAYOUT_MAIN_VOLUME_PAYLOAD,"true","0");
    test_param.payload = volumePayload;
    test_param.payload_length = strlen(volumePayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code, 200);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_VOLUME);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_volumeLevel.action_type,REMOTE_ACTION_SET_AUDIO_VOLUME);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_volumeLevel.data.value,0);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_mute.action_type,REMOTE_ACTION_SET_AUDIO_STATUS);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_mute.data.enable,FALSE);
    }
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();
}
void Test_REF_DEVICES_AUDIOTRACK_CHANGE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_PLAYOUT_MAIN_URI,
                                               strlen(REF_DEVICES_PLAYOUT_MAIN_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /*valid URI valid payload*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

   /*Invalid URI valid payload*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_INVALID_URI);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*valid URI invalid payload 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*valid URI invalid payload 2*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_AUDIOTRACK_CHANGE_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code, 400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}
void Test_REF_DEVICES_DEVICES(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_URI,
                                               strlen(REF_DEVICES_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_DEVICE_QUOTA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_URI,
                                               strlen(REF_DEVICES_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    ULONG disk_full_space = 420*1024*1024;
    ULONG disk_free_space = 210*1024*1024;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTV_CONTROL_DISKFULLSIZE,&disk_full_space);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTV_CONTROL_DISKFREESIZE,&disk_free_space);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /*when disk free space is 0 */
    disk_full_space = 420*1024*1024;
    disk_free_space = 0;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTV_CONTROL_DISKFULLSIZE,&disk_full_space);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTV_CONTROL_DISKFREESIZE,&disk_free_space);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /*when both disk free space, full diskspace is 0 */
    disk_full_space = 0;
    disk_free_space = 0;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTV_CONTROL_DISKFULLSIZE,&disk_full_space);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTV_CONTROL_DISKFREESIZE,&disk_free_space);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&request_params)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_SPEED(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_PLAYOUT_MAIN_SPEED_URI,
                                               strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    XSTATUS xStatus;
    char speedPayload [255] = {0};
    STREAM_TYPE streamType = STREAM_TYPE_NONE;
    char available_speeds[256] = {0};
    int  http_s_code = 0;
    char *token = NULL;
    char *save_token_1 = NULL;
    char *save_token_2 = NULL;

    /*valid uri*/
    test_param = request_params;
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    CU_ASSERT_STRING_EQUAL(f_SPCallback_respBuffer,"{\"playbackSpeed\":\"1/2\"}")
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*valid uri, invalid state*/
    test_param = request_params;
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);

    xStatus = XSTATUS_ERROR;
    streamType = STREAM_TYPE_PLAYBACK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETSPEED_STATUS,&xStatus);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE, &streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*valid uri, invalid state*/
    test_param = request_params;
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);

    xStatus = XSTATUS_ERROR;
    streamType = STREAM_TYPE_LIVE;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETSPEED_STATUS,&xStatus);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE, &streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    CU_ASSERT_STRING_EQUAL(f_SPCallback_respBuffer,"{\"playbackSpeed\":\"1\"}")
    resetCallbackDefaults();
    xStatus = XSTATUS_OK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETSPEED_STATUS,&xStatus);

    /*valid uri, valid state for PUT, valid speed on live*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"1");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    streamType = STREAM_TYPE_LIVE;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.action_type,REMOTE_ACTION_STREAMPLAYER_SET_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.data.remote_play_params.playback_config.speed,1000);
    }
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    streamType = STREAM_TYPE_PLAYBACK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    /*valid uri, valid state for PUT, invalid speed on live*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"2");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    streamType = STREAM_TYPE_LIVE;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    streamType = STREAM_TYPE_PLAYBACK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    /*valid uri, valid state for PUT, invalid speed on live*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"1/2");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    streamType = STREAM_TYPE_LIVE;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    streamType = STREAM_TYPE_PLAYBACK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    /*valid uri, valid state for PUT, in playback*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"2");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    streamType = STREAM_TYPE_PLAYBACK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.action_type,REMOTE_ACTION_STREAMPLAYER_SET_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.data.remote_play_params.playback_config.speed,2000);
    }
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*put speed - min fraction value (not in allowed range, if it does get added to player speed schema, change response code check to 200.)*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"-99/99");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    /*if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.action_type,REMOTE_ACTION_STREAMPLAYER_SET_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.data.remote_play_params.playback_config.speed,-1000);
    }*/
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put speed - 30*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"30");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.action_type,REMOTE_ACTION_STREAMPLAYER_SET_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.data.remote_play_params.playback_config.speed,30000);
    }
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put speed - 1/30 (not in allowed range, if it does get added to player speed schema change response code check to 200.)*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"1/30");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
/*    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.action_type,REMOTE_ACTION_STREAMPLAYER_SET_SPEED);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.data.remote_play_params.playback_config.speed,33);
    }*/
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put speed -invalid uri 1 /speed/something */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_1;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_1);
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"2");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put speed -invalid uri 2 - /speed2*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_URI_2);
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"2");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put speed -invalid payload - "playbackSpeedS" for "playbackSpeed" */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*out of range: 0, [1-99],-[1-99],[(0-99)/(1-99)], -[(0-99)/(1-99)]*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);

    /*out of range: 100*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"100");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*out of range: -213*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"-213");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*out of range: 4/0*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"4/0");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*out of range: 43333/4*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"43333/4");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*out of range: 4/2222*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"4/2222");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*invalid number: ----25*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"----25");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*invalid number: empty speed ''*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*invalid number: empty speed 2 ' '*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD," ");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*invalid number: extra '/' charecter "1//2"*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"1//2");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*invalid number: extra '/' '1/2/3'*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"1/2/3");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*invalid number: escape sequence instead of '/' '1\\\4'*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"1\\\4");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*invalid number: hex input '1/a'*/
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"1/a");
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*invalid number: string overflow > VWSS_SPEED_STRING_LENGTH*/
    char num[VWS_TEMP_STRING_LENGTH_32B+5];
    memset(num,'1',sizeof(num));
    num[VWS_TEMP_STRING_LENGTH_32B+4] = 0;
    sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,num);
    test_param.payload = speedPayload;
    test_param.payload_length = strlen(speedPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetOSQEasyPost_PassThroughValues();
    resetCallbackDefaults();

    /*put speed - supported speeds config overflow*/
    const char *config_file = "/tmp/config/vwss.cfg";
    const char *config_bkp_file = "/tmp/config/vwss_bkp.cfg";
    vwss_sp_ref_devices_req_reset_Cached_playback_speeds();
    if(vws_test_util_rename_file(config_file,config_bkp_file))
    {
        CU_FAIL("[rename failed]could not test invalid config file (property len > max len) scenario.");
    }
    else
    {
        if(vws_test_util_overwrite_file(config_file,INVALID_CONFIG_FILE_CONTENT))
        {
            CU_FAIL("[file overwrite failed]could not test invalid config file (property len > max len) scenario.");
        }
        else
        {
            TEST_PRINT(("validating supported property value overflow"));
            test_param = request_params;
            sprintf(test_param.method,"%s","PUT");
            test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
            test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
            sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,"2");
            test_param.payload = speedPayload;
            test_param.payload_length = strlen(speedPayload);
            CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
            CU_ASSERT_EQUAL(http_status_code,500);
            TEST_PRINT(("status[%d]",http_status_code));
            resetOSQEasyPost_PassThroughValues();
            resetCallbackDefaults();
        }
        vws_test_util_rename_file(config_bkp_file,config_file);
    }

    /*put speed - supported speeds from config*/
    /*
    * Read available speeds from vwss.cfg.
    * Should get 200 response for them all.
    * Also check the decimal value of the speed passed in apptask payload.
    *
    * If "SUPPORTED_PLAYBACK_SPEEDS" is not configured in vwss.cfg,
    * then check for 403 response for all speeds defined in playerSpeed.schema
    */
    vwss_sp_ref_devices_req_reset_Cached_playback_speeds();
    if(strlen(f_supported_playback_speeds))
    {
        sprintf(available_speeds,"%s",f_supported_playback_speeds);
        http_s_code = 200;
    }
    else
    {
        TEST_PRINT(("no configured speeds."));
        if(VWS_STATUS_SETTING_NOT_FOUND == f_FillSupportedSpeeds_status
            || SYSTEMCONFIG_STATUS_OK == f_FillSupportedSpeeds_status)
        {
            sprintf(available_speeds,"%s",ALLOWED_PLAYBACK_SPEEDS);/*copying speeds defined in playerSpeed.schema*/
            http_s_code = 403;
        }
        else
        {
            CU_FAIL("error in reading config file, cannot test speed trick modes.");
        }
    }

    token = strtok_r(available_speeds,VWSS_SPEED_SEARCH_PATTERN,&save_token_1);
    while(token)
    {
        TEST_PRINT(("validating speed [%s]",token));
        test_param = request_params;
        sprintf(test_param.method,"%s","PUT");
        test_param.path = REF_DEVICES_PLAYOUT_MAIN_SPEED_URI;
        test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_SPEED_URI);
        sprintf(speedPayload,REF_DEVICES_PLAYOUT_MAIN_SPEED_PAYLOAD,token);
        test_param.payload = speedPayload;
        test_param.payload_length = strlen(speedPayload);
        CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
        CU_ASSERT_EQUAL(http_status_code,403);
        TEST_PRINT(("[%d]",http_status_code));
#else
        CU_ASSERT_EQUAL(http_status_code,http_s_code);
        TEST_PRINT(("token[%s] , http status[%d], expected http status[%d]",token,http_status_code,http_s_code));
        if(200 == http_status_code)
        {
            CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_SPEED);
            CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.action_type,REMOTE_ACTION_STREAMPLAYER_SET_SPEED);
            long s = 1000;
            char * n = token;
            if(token[0] == '-')
            {
                s = -s;
                n++;
            }
            char * n_tok = strtok_r(n,"/",&save_token_2);
            if(n_tok)
            {
                s = s*atoi(n_tok);
                n_tok = strtok_r(NULL,"/",&save_token_2);
                if(n_tok)
                {
                    if(atoi(n_tok))
                    {
                        s = s/atoi(n_tok);
                    }
                    else
                    {
                        CU_FAIL("attempting to divide by zero. Should not have gotten 200.http status");
                    }
                }
            }
            else
            {
                s= s*atoi(n);
            }
            CU_ASSERT_EQUAL(f_OSQEasyPost_payload_speed.data.remote_play_params.playback_config.speed,s);
            TEST_PRINT(("speed [%d], expected speed [%d]",s,f_OSQEasyPost_payload_speed.data.remote_play_params.playback_config.speed));
        }
#endif
        resetOSQEasyPost_PassThroughValues();
        resetCallbackDefaults();

        token = strtok_r(NULL,":%s:",&save_token_1);
    }

}

void Test_REF_DEVICES_POSITION(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_1,
                                               strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_1),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    XSTATUS xStatus;
    XDURATION duration = 0L;
    LONG current_position = 0L;
    char positionPayload [255] = {0};
    STREAM_TYPE streamType = STREAM_TYPE_NONE;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    RB_STATES   rb_state = RB_STATE_NONE;
    BOOLEAN     rb_allowed = FALSE;
    REVIEWBUFFER_START_STATE rb_start_state = REVIEWBUFFER_START_STATE_SUCCESS;
#endif
    /*valid uri*/
    test_param = request_params;
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    xStatus = XSTATUS_OK;
    current_position = 3000;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_STATUS,&xStatus);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_POSITION,&current_position);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    CU_ASSERT_STRING_EQUAL(f_SPCallback_respBuffer,"{\"position\":3}")
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*valid uri, invalid state*/
    test_param = request_params;
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    xStatus = XSTATUS_ERROR;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_STATUS,&xStatus);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    xStatus = XSTATUS_OK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_STATUS,&xStatus);

    /*put position -invalid uri 1 /position/something */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_1;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_1);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -invalid uri 2 /position123 */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_URI_2);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -invalid payload - "myposition" for "position" */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    test_param.payload = REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -valid uri and payload */
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);
    xStatus = XSTATUS_OK;
    current_position = 3000;
    duration = 45000;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_STATUS,&xStatus);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_POSITION,&current_position);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMGETREALDURATION_DURATION,&duration);
    streamType = STREAM_TYPE_PLAYBACK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_POSITION);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_position.action_type,REMOTE_ACTION_STREAMPLAYER_SET_POSITION);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_position.data.remote_play_params.playback_config.position,40000);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_position.data.remote_play_params.playback_config.offset,XPOSITION_OFFSET_START);
    }
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position - negative position*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"-10");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -'position > real duration'*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"50");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);
    xStatus = XSTATUS_OK;
    current_position = 30000;
    duration = 45000;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_STATUS,&xStatus);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_POSITION,&current_position);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMGETREALDURATION_DURATION,&duration);
    streamType = STREAM_TYPE_PLAYBACK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code,400);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();


    /*put position -'position == 0'*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"0");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);
    xStatus = XSTATUS_OK;
    current_position = 5000;
    duration = 45000;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_STATUS,&xStatus);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_POSITION,&current_position);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMGETREALDURATION_DURATION,&duration);
    streamType = STREAM_TYPE_PLAYBACK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code,200);
    if(200 == http_status_code)
    {
        CU_ASSERT_EQUAL(f_OSQEasyPost_event,EV_VWSS_CCS_PLAYOUT_MAIN_POSITION);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_position.action_type,REMOTE_ACTION_STREAMPLAYER_SET_POSITION);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_position.data.remote_play_params.playback_config.position,0);
        CU_ASSERT_EQUAL(f_OSQEasyPost_payload_position.data.remote_play_params.playback_config.offset,XPOSITION_OFFSET_START);
    }
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -on live*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"15");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);
    xStatus = XSTATUS_OK;
    current_position = 5000;
    duration = 45000;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_STATUS,&xStatus);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_POSITION,&current_position);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMGETREALDURATION_DURATION,&duration);
    streamType = STREAM_TYPE_LIVE;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    /*put position -review buffer error - ca error*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);

    rb_state = RB_STATE_CLEANUP_REQUESTED;
    rb_allowed = FALSE;
    rb_start_state = REVIEWBUFFER_START_STATE_CARD_ERROR;
    streamType = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;

    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE,&rb_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE,&rb_allowed);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR,&rb_start_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -review buffer error - hdd power off*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);

    rb_state = RB_STATE_CLEANUP_REQUESTED;
    rb_allowed = FALSE;
    rb_start_state = REVIEWBUFFER_START_STATE_HDD_POWER_OFF;
    streamType = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;

    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE,&rb_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE,&rb_allowed);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR,&rb_start_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -review buffer error - pvr not enabled*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);

    rb_state = RB_STATE_CLEANUP_REQUESTED;
    rb_allowed = FALSE;
    rb_start_state = REVIEWBUFFER_START_STATE_PVR_NOT_ENABLED;
    streamType = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;

    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE,&rb_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE,&rb_allowed);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR,&rb_start_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -review buffer error - xtv not supported*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);

    rb_state = RB_STATE_CLEANUP_REQUESTED;
    rb_allowed = FALSE;
    rb_start_state = REVIEWBUFFER_START_STATE_XTV_NOT_SUPPORTED;
    streamType = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;

    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE,&rb_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE,&rb_allowed);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR,&rb_start_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -review buffer error - service not allowed*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);

    rb_state = RB_STATE_CLEANUP_REQUESTED;
    rb_allowed = FALSE;
    rb_start_state = REVIEWBUFFER_START_STATE_NOT_ALLOWED_SERVICE;
    streamType = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;

    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE,&rb_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE,&rb_allowed);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR,&rb_start_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -review buffer error - live in fast zap*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);

    rb_state = RB_STATE_CLEANUP_REQUESTED;
    rb_allowed = FALSE;
    rb_start_state = REVIEWBUFFER_START_STATE_LIVE_IN_FASTZAP;
    streamType = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;

    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE,&rb_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE,&rb_allowed);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR,&rb_start_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code,500);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -review buffer error - event not found*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);

    rb_state = RB_STATE_CLEANUP_REQUESTED;
    rb_allowed = FALSE;
    rb_start_state = REVIEWBUFFER_START_STATE_EVENT_NOT_FOUND;
    streamType = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;

    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE,&rb_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE,&rb_allowed);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR,&rb_start_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code,500);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*put position -review buffer error - unknown*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_PLAYOUT_MAIN_POSITION_URI;
    test_param.path_length = strlen(REF_DEVICES_PLAYOUT_MAIN_POSITION_URI);
    sprintf(positionPayload,REF_DEVICES_PLAYOUT_MAIN_POSITION_PAYLOAD,"40");
    test_param.payload = positionPayload;
    test_param.payload_length = strlen(positionPayload);

    rb_state = RB_STATE_CLEANUP_REQUESTED;
    rb_allowed = FALSE;
    rb_start_state = REVIEWBUFFER_START_STATE_UNKNOWN;
    streamType = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;

    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE,&rb_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE,&rb_allowed);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR,&rb_start_state);
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE,&streamType);

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_OPEN_APP_SUPPORT
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code,500);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();
#endif
}

void Test_REF_DEVICES_DEVICE_ID(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICE_ID_URI,
                                               strlen(REF_DEVICE_ID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    STATUS chip_id_status = OK;

    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));

    /*get device id return error*/
    test_param = request_params;

    chip_id_status = ERROR;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_STATUS,&chip_id_status);
    VWSS_Util_Reset_Cached_DeviceId();

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]",http_status_code));

    /*invalid device id*/
    test_param = request_params;
    test_param.path = REF_DEVICE_ID_URI_INVALID;
    test_param.path_length = strlen(REF_DEVICE_ID_URI_INVALID);

    chip_id_status = OK;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_STATUS,&chip_id_status);
    VWSS_Util_Reset_Cached_DeviceId();

    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
}

void Test_REF_DEVICES_PLAYSESSIONS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", REF_DEVICES_PLAYSESSIONS_URI,
                                               strlen(REF_DEVICES_PLAYSESSIONS_URI),
                                               REF_DEVICES_PLAY_SESSION_QUERY_PARAM_VALID,
                                               strlen(REF_DEVICES_PLAY_SESSION_QUERY_PARAM_VALID),
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /*Transcode profile is not passed*/
    test_param = request_params;
    test_param.query = REF_DEVICES_QUERY_PARAM;
    test_param.query_length = strlen(REF_DEVICES_QUERY_PARAM);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,400);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /* valid transcode query*/
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,201);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);

    /* Invalid transcode profile*/
    test_param = request_params;
    test_param.query = REF_DEVICES_PLAY_SESSION_TRANSCODE_PROFILE_INVALID;
    test_param.query_length = strlen(REF_DEVICES_PLAY_SESSION_TRANSCODE_PROFILE_INVALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,400);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /* Plays session for live streaming with invalid transcode profile*/
    test_param = request_params;
    test_param.query = REF_DEVICES_QUERY_PARAM_LIVE_SESSION_INAVLID;
    test_param.query_length = strlen(REF_DEVICES_QUERY_PARAM_LIVE_SESSION_INAVLID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*Second session creation for transcode */
    test_param = request_params;
    test_param.query = REF_DEVICES_PLAY_SESSION_QUERY_PARAM_VALID;
    test_param.query_length = strlen(REF_DEVICES_PLAY_SESSION_QUERY_PARAM_VALID);
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,403);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

}

void Test_REF_DEVICES_SESSION_ID(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_PLAYSESSIONS_SESSIONID_URI,
                                               strlen(REF_DEVICES_PLAYSESSIONS_SESSIONID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,200);
#else
    CU_ASSERT_EQUAL(http_status_code, 403);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    test_param.query = REF_DEVICES_PLAY_SESSION_LPP_QUERY_PARAM_VALID;
    test_param.query_length = strlen(REF_DEVICES_PLAY_SESSION_LPP_QUERY_PARAM_VALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,200);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,404);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
}

void Test_REF_DEVICES_PLAYSESSIONID_KEEPALIVE(void)
{
    VWSS_SP_REQUEST_PARAMS keepalive_request_params =  { "POST", REF_DEVICES_PLAYSESSIONS_SESSIONID_KEEPALIVE,
                                               strlen(REF_DEVICES_PLAYSESSIONS_SESSIONID_KEEPALIVE),
                                               NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS playsessions_request_params =  { "POST", REF_DEVICES_PLAYSESSIONS_URI,
                                           strlen(REF_DEVICES_PLAYSESSIONS_URI),
                                           REF_DEVICES_PLAY_SESSION_QUERY_PARAM_VALID, strlen(REF_DEVICES_PLAY_SESSION_QUERY_PARAM_VALID),
                                            NULL, 0,
                                            (void *)mydata,
                                            SPCallback};

    VWSS_SP_REQUEST_PARAMS playsessionid_requestparam =  { "GET", REF_DEVICES_PLAYSESSIONS_SESSIONID_URI,
                                               strlen(REF_DEVICES_PLAYSESSIONS_SESSIONID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /*create a playsession*/
    test_param = playsessions_request_params;
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,201);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*invoke post on keepalive URL; should return success*/
    test_param = keepalive_request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,200);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();


    /*invoke post on wrong keepalive URL; */
    test_param = keepalive_request_params;
    test_param.path = "/devices/3132333435363738/playsessions/1/keepA";
    test_param.path_length = strlen("/devices/3132333435363738/playsessions/1/keepA");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();


    /*get on keepalive URL; should fail*/
    test_param = keepalive_request_params;
    sprintf(test_param.method,"%s","GET");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*delete on keepalive URL; should fail*/
    test_param = keepalive_request_params;
    sprintf(test_param.method,"%s","DELETE");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*PUT on keepalive URL; should fail*/
    test_param = keepalive_request_params;
    sprintf(test_param.method,"%s","PUT");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);

    /*delete the playsesison*/
    test_param = playsessionid_requestparam;
    sprintf(test_param.method,"%s","DELETE");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,200);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

    /*invoke keepalive now; playsession should not be found and error returned*/
    test_param = keepalive_request_params;
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef ENABLE_MEDIA_GATEWAY
    CU_ASSERT_EQUAL(http_status_code,404);
#else
    CU_ASSERT_EQUAL(http_status_code, 405);
#endif
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    resetOSQEasyPost_PassThroughValues();

}

void Test_REF_DEVICES_APPLICATIONS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_APPLICATIONS_URI,
                                               strlen(REF_DEVICES_APPLICATIONS_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
}

void Test_REF_DEVICES_APPLICATION_ID(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_APPLICATIONS_APPID_URI,
                                               strlen(REF_DEVICES_APPLICATIONS_APPID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
}

void Test_REF_DEVICES_KEY(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_KEY_URI,
                                               strlen(REF_DEVICES_KEY_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*Null payload */
     test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.payload = NULL;
    test_param.payload_length = 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*Invalid payload */
     test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.payload = REF_DEVICES_KEY_PAYLOAD_INVALID;
    test_param.payload_length = strlen(REF_DEVICES_KEY_PAYLOAD_INVALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_DIALOGUE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_DIALOGUE_URI,
                                               strlen(REF_DEVICES_DIALOGUE_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    /*valid request */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    TEST_PRINT(("[%d]",http_status_code));

    /*invalid uri*/
    test_param.path = REF_DEVICES_DIALOGUE_URI_INVALID_1;
    test_param.path_length = strlen(REF_DEVICES_DIALOGUE_URI_INVALID_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*invalid uri*/
    test_param.path = REF_DEVICES_DIALOGUE_URI_INVALID_2;
    test_param.path_length = strlen(REF_DEVICES_DIALOGUE_URI_INVALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*invalid method*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICE_STATUS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_STATUS_URI,
                                               strlen(REF_DEVICES_STATUS_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_STATUS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_STATUS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri - keyword after a valid URI */
    test_param.path = REF_DEVICES_STATUS_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_STATUS_INVALID_URI_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICE_QUOTA(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_QUOTA_URI,
                                               strlen(REF_DEVICES_QUOTA_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_QUOTA_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_QUOTA_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri - keyword after a valid URI */
    test_param.path = REF_DEVICES_QUOTA_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_QUOTA_INVALID_URI_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICE_SETTING_LOCAL_PVR_ENABLE_STATUS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_PBT_SETTINGS_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_PBT_SETTINGS_VALID_URI),
                                               NULL, 0,
                                               NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri */
    test_param = request_params;
    test_param.path = REF_DEVICES_SETTINGS_PBT_SETTINGS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_PBT_SETTINGS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & Valid payload 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.payload = REF_DEVICES_SETTINGS_PBT_SETTINGS_VALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_PBT_SETTINGS_VALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & Valid payload 2*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.payload = REF_DEVICES_SETTINGS_PBT_SETTINGS_VALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_PBT_SETTINGS_VALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & Invalid payload 1*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.payload = REF_DEVICES_SETTINGS_PBT_SETTINGS_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_PBT_SETTINGS_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & Invalid payload 2*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.payload = REF_DEVICES_SETTINGS_PBT_SETTINGS_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_PBT_SETTINGS_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTINGS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_URI,
                                               strlen(REF_DEVICES_SETTINGS_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTINGS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_NAME_ETHERNET_CONN_INFO(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTING_NETWORK_ETHERNET_VALID_URI,
                                               strlen(REF_DEVICES_SETTING_NETWORK_ETHERNET_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTING_NETWORK_ETHERNET_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_NETWORK_ETHERNET_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}


void Test_REF_DEVICES_SETTING_NAME_FTISETUPDONE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTING_FTISETUPDONE_URI,
                                               strlen(REF_DEVICES_SETTING_FTISETUPDONE_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTING_FTISETUPDONE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_FTISETUPDONE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_NAME_LNB(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_LNB_ID_PUT_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_LNB_ID_PUT_VALID_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTINGS_LNB_ID_VALID_PAYLOAD_1,
                                               strlen(REF_DEVICES_SETTINGS_LNB_ID_VALID_PAYLOAD_1),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri & payload */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload */
    test_param.payload = REF_DEVICES_SETTINGS_LNB_ID_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_LNB_ID_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload */
    test_param.payload = REF_DEVICES_SETTINGS_LNB_ID_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_LNB_ID_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid payload */
    test_param.path = REF_DEVICES_SETTINGS_LNB_PUT_VALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_LNB_PUT_VALID_URI);

    test_param.payload = REF_DEVICES_SETTINGS_LNB_VALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_LNB_VALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload */
    test_param.payload = REF_DEVICES_SETTINGS_LNB_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_LNB_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload */
    test_param.payload = REF_DEVICES_SETTINGS_LNB_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_LNB_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

      /* valid URI for DCSS */
    test_param.path = REF_DEVICES_SETTINGS_LNB_PUT_VALID_DCSS_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_LNB_PUT_VALID_DCSS_URI);
    test_param.payload = NULL; /* Payload is empty */
    test_param.payload_length = 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI for DCSS */
    test_param.path = REF_DEVICES_SETTINGS_LNB_PUT_INVALID_DCSS_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_LNB_PUT_INVALID_DCSS_URI);
    test_param.payload = NULL; /* Payload is empty */
    test_param.payload_length = 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - GET */
    sprintf(test_param.method,"%s","GET");
    test_param.path = REF_DEVICES_SETTINGS_LNB_GET_VALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_LNB_GET_VALID_URI);
    test_param.payload = NULL;
    test_param.payload_length = 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_SETTING_NAME_VIDEO_OUTPUT_SETTINGS(void)
{
     VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI,
                                               strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID_1,
                                               strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID_1),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri & payload */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_VALID_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & invalid payload */
    test_param.payload = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_4;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_4);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_5;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_PAYLOAD_INVALID_5);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri */
    sprintf(test_param.method,"%s","GET");
    test_param.path = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_VIDEO_OUTPUT_SETTINGS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_SETTING_NAME_AUDIO_OUTPUT_SETTINGS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_URI,
                                               strlen(REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_URI),
                                               NULL, 0,
                                               NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_AUDIO_OUTPUT_SETTINGS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}


void Test_REF_DEVICES_SETTING_NAME_TUNERS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_TUNERS_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_TUNERS_VALID_URI),
                                               NULL, 0,
                                               NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid tuners uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid tuners uri*/
    test_param.path = REF_DEVICES_SETTINGS_TUNERS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_TUNERS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_NAME_TUNER_ID(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_VALID_TUNER_ID,
                                               strlen(REF_DEVICES_SETTINGS_VALID_TUNER_ID),
                                               NULL, 0,
                                               NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid tuner id uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid tuner id uri*/
    test_param.path = REF_DEVICES_SETTINGS_INVALID_TUNER_ID;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_INVALID_TUNER_ID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_NAME_NETWORKS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_NETWORKS_INVALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_NETWORKS_INVALID_URI),
                                               NULL, 0, NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Invalid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI */
    test_param.path = REF_DEVICES_SETTINGS_NETWORKS_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_NETWORKS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_NAME_ENTRYPOINTS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_ENTRYPOINTS_INVALID_URI_1,
                                               strlen(REF_DEVICES_SETTINGS_ENTRYPOINTS_INVALID_URI_1),
                                               NULL, 0, NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Invalid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param.path = REF_DEVICES_SETTINGS_ENTRYPOINTS_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_ENTRYPOINTS_INVALID_URI_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_TUNE_TO_ENTRYPOINT(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_PAYLOAD,
                                               strlen(REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_PAYLOAD),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid tune to broadcast entry point request*/
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    // InValid URI - tune to broadcast entry point request
    test_param.path = REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();


    // InValid Payload - tune to broadcast entry point request
    test_param.path = REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_URI);
    test_param.payload = REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();


    // InValid Payload -  tune to broadcast entry point request
    test_param.path = REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_VALID_URI);
    test_param.payload = REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_TUNE_TO_ENTRYPOINT_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_SET_ENTRYPOINT_ID(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_ENTRYPOINT_ID_INVALID_URI_1,
                                               strlen(REF_DEVICES_SETTINGS_ENTRYPOINT_ID_INVALID_URI_1),
                                               NULL, 0,
                                               REF_DEVICES_SETTINGS_ENTRYPOINT_ID_VALID_PUT_PAYLOAD_1,
                                               strlen(REF_DEVICES_SETTINGS_ENTRYPOINT_ID_VALID_PUT_PAYLOAD_1),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Invalid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param.path = REF_DEVICES_SETTINGS_ENTRYPOINT_ID_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_ENTRYPOINT_ID_INVALID_URI_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_SET_FTISETUPDONE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTING_FTISETUPDONE_URI,
                                               strlen(REF_DEVICES_SETTING_FTISETUPDONE_URI),
                                                NULL, 0,
                                                REF_DEVICES_SETTINGS_FTISETUPDONE_VALID_PUT_PAYLOAD_1,
                                                strlen(REF_DEVICES_SETTINGS_FTISETUPDONE_VALID_PUT_PAYLOAD_1),
                                                (void *)mydata,
                                                SPCallback,HTTP_PUT};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri ,Valid Payload, setupdone = false*/
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri ,Valid Payload, setupdone = true*/
    test_param.path = REF_DEVICES_SETTING_FTISETUPDONE_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_FTISETUPDONE_URI);
    test_param.payload = REF_DEVICES_SETTINGS_FTISETUPDONE_VALID_PUT_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FTISETUPDONE_VALID_PUT_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTING_FTISETUPDONE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_FTISETUPDONE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*Valid uri,Invalid Payload*/
    test_param.path = REF_DEVICES_SETTING_FTISETUPDONE_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_FTISETUPDONE_URI);
    test_param.payload = REF_DEVICES_SETTINGS_FTISETUPDONE_INVALID_PUT_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FTISETUPDONE_INVALID_PUT_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_NAME_ADULTFILTERINGENABLED(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI,
                                               strlen(REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    BOOLEAN isConnected = FALSE;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    /* Valid uri - GET */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri - GET */
    test_param.path = REF_DEVICES_SETTING_ADULTFILTERINGENABLED_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_ADULTFILTERINGENABLED_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Unsupported method */
    sprintf(test_param.method,"%s","POST");
    test_param.path = REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* Valid uri and payload - PUT  - Connected mode*/
    sprintf(test_param.method,"%s","PUT");
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = TRUE;
    test_param.path = REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI);
    test_param.payload = REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_VALID_PAYLOAD);
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    CU_ASSERT_FALSE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_ADULT_FILTER_BIT_MASK);
    resetCallbackDefaults();

    /* Valid uri and payload - PUT  - TLC mode*/
    sprintf(test_param.method,"%s","PUT");
    general_settings_ex.cloud_sync_flag = 0x0;
    isConnected = FALSE;
    test_param.path = REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI);
    test_param.payload = REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_VALID_PAYLOAD);
    Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN,&isConnected);
    STORAGE_API_PutGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    CU_ASSERT_TRUE(general_settings_ex.cloud_sync_flag & E_NV_GSEX_CS_ADULT_FILTER_BIT_MASK);
    resetCallbackDefaults();

    /* invalid uri and valid payload - PUT */
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_SETTING_ADULTFILTERINGENABLED_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_ADULTFILTERINGENABLED_INVALID_URI);
    test_param.payload = REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri and invalid payload1 - PUT */
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI);
    test_param.payload = REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_INVALID_PAYLOAD1;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_INVALID_PAYLOAD1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri and invalid payload2 - PUT */
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI);
    test_param.payload = REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_INVALID_PAYLOAD2;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_INVALID_PAYLOAD2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri and invalid payload3 - PUT */
    sprintf(test_param.method,"%s","PUT");
    test_param.path = REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_ADULTFILTERINGENABLED_URI);
    test_param.payload = REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_INVALID_PAYLOAD3;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_ADULT_FILTERING_ENABLED_INVALID_PAYLOAD3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}
#ifdef FEATURE_BLUETOOTH
void Test_REF_DEVICES_BLUETOOTH_START_SCAN(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_BLUETOOTH_START_SCAN_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_BLUETOOTH_START_SCAN_VALID_URI),
                                               NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param = request_params;
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_BLUETOOTH_START_SCAN_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_BLUETOOTH_START_SCAN_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_BLUETOOTH_CANCEL_SCAN(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", REF_DEVICES_SETTINGS_BLUETOOTH_CANCEL_SCAN_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_BLUETOOTH_CANCEL_SCAN_VALID_URI),
                                               NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param = request_params;
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_BLUETOOTH_CANCEL_SCAN_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_BLUETOOTH_CANCEL_SCAN_VALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}


void Test_REF_DEVICES_BLUETOOTH_DEVICE_LIST(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_BLUETOOTH_GET_SCANNED_DEVICES_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_BLUETOOTH_GET_SCANNED_DEVICES_VALID_URI),
                                               NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("200 = [%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param = request_params;
    test_param.path = REF_DEVICES_SETTINGS_BLUETOOTH_GET_SCANNED_DEVICES_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_BLUETOOTH_GET_SCANNED_DEVICES_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("400 = [%d]",http_status_code));
    resetCallbackDefaults();
}


void Test_REF_DEVICES_BLUETOOTH_PAIR_DEVICE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_VALID_URI),
                                               NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param = request_params;
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*Invalid method*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_BLUETOOTH_CANCEL_PAIRING(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_VALID_URI),
                                               NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param = request_params;
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_BLUETOOTH_PAIR_DEVICE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*Invalid method*/
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}


void Test_REF_DEVICES_BLUETOOTH_REMOVE_CONNECTED_DEVICE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_PAIRED_DEVICE_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_PAIRED_DEVICE_VALID_URI),
                                               REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_DEVICE_VALID_QUERY, strlen(REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_DEVICE_VALID_QUERY),
                                               NULL,
                                               0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param = request_params;
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_PAIRED_DEVICE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_BLUETOOTH_REMOVE_PAIRED_DEVICE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*Invalid method*/
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}
void Test_REF_DEVICES_BLUETOOTH_CONNECT_DEVICE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_VALID_URI),
                                               NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param = request_params;
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*Invalid method*/
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_BLUETOOTH_DISCONNECT_DEVICE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_VALID_URI),
                                               NULL, 0,
                                               NULL,
                                               0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param = request_params;
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT_TO_PAIRED_DEVICE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /*Invalid method*/
    test_param = request_params;
    sprintf(test_param.method,"%s","POST");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}


#endif


#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
void Test_REF_DEVICES_WIFI_OPERATING_STATUS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_WIFI_OPERATING_STATUS_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_WIFI_OPERATING_STATUS_VALID_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTING_WIFI_OPERATING_STATUS_PAYLOAD_VALID,
                                               strlen(REF_DEVICES_SETTING_WIFI_OPERATING_STATUS_PAYLOAD_VALID),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    UBYTE wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;

    /* Valid URI and payload */
    test_param = request_params;
    wifi_device_handle = 101;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE,&wifi_device_handle);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid payload */
    test_param.payload = REF_DEVICES_SETTING_WIFI_OPERATING_STATUS_PAYLOAD_INVALID;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_WIFI_OPERATING_STATUS_PAYLOAD_INVALID);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param.path = REF_DEVICES_SETTINGS_WIFI_OPERATING_STATUS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_OPERATING_STATUS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_WIFI_ACCESS_POINTS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_WIFI_ACCESS_POINTS_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_WIFI_ACCESS_POINTS_VALID_URI),
                                               NULL, 0,
                                               NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    UBYTE wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    UBYTE wifi_power_mode = WIFI_POWER_MODE_OFF;

    /* Valid URI */
    test_param = request_params;
    wifi_device_handle = 101;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE,&wifi_device_handle);
    wifi_power_mode = WIFI_POWER_MODE_ON;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE,&wifi_power_mode);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid wifi device handle */
    wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE,&wifi_device_handle);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* wifi power mode off */
    wifi_power_mode = WIFI_POWER_MODE_OFF;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE,&wifi_power_mode);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();


    test_param = request_params;
    test_param.query = REF_DEVICES_WIFI_ALLOW_DUP_SSID_VALID;
    test_param.query_length = strlen(REF_DEVICES_WIFI_ALLOW_DUP_SSID_VALID);
    wifi_device_handle = 101;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE,&wifi_device_handle);
    wifi_power_mode = WIFI_POWER_MODE_ON;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE,&wifi_power_mode);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param = request_params;
    test_param.query = REF_DEVICES_WIFI_ALLOW_DUP_SSID_INVALID;
    test_param.query_length = strlen(REF_DEVICES_WIFI_ALLOW_DUP_SSID_INVALID);
    wifi_device_handle = 101;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE,&wifi_device_handle);
    wifi_power_mode = WIFI_POWER_MODE_ON;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE,&wifi_power_mode);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param.path = REF_DEVICES_SETTINGS_WIFI_ACCESS_POINTS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_ACCESS_POINTS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_WIFI_SCANNING(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", REF_DEVICES_SETTINGS_WIFI_SCANNING_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_WIFI_SCANNING_VALID_URI),
                                               NULL, 0,
                                               NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    UBYTE wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    UBYTE wifi_power_mode = WIFI_POWER_MODE_OFF;

    /* Valid URI */
    test_param = request_params;
    wifi_device_handle = 101;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE,&wifi_device_handle);
    wifi_power_mode = WIFI_POWER_MODE_ON;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE,&wifi_power_mode);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid wifi device handle */
    wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE,&wifi_device_handle);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* wifi power mode off */
    wifi_power_mode = WIFI_POWER_MODE_OFF;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE,&wifi_power_mode);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,403);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI */
    test_param.path = REF_DEVICES_SETTINGS_WIFI_SCANNING_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_SCANNING_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_CONNECT_TO_WIFI_AP(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_URI_1,
                                               strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_URI_1),
                                               NULL, 0,
                                               REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_1,
                                               strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_1),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Invalid URI(1) valid payload - manual*/
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI(2) valid payload - manual*/
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_URI_2;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_URI_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI(3) valid payload - manual*/
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_URI_3;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_URI_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload(1)  - manual*/
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_URI);
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload(1)  - network*/
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_NW_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_NW_URI);
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload(2)*/
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_INVALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Valid Payload  - manual*/
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_URI);
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload  - manual,pin - WEP64 */
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_URI);
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_5;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_5);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload  - manual,pin - WEP128 */
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_URI);
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_6;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_6);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload  - manual,pin - WPA */
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_URI);
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_7;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_7);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload  - manual,pin - WPA2 */
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_URI);
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_8;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_8);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Valid Payload  - network*/
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_NW_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_NW_URI);
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Valid Payload(1)  - network*/
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_URI);
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Valid Payload  - WPS Pin*/
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Valid Payload  - WPS Pushbutton*/
    test_param.payload = REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_4;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_VALID_PAYLOAD_4);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_DISCONNECT_FROM_WIFI_AP(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", REF_DEVICES_SETTINGS_WIFI_CONNECT_URI,
                                               strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_URI),
                                               NULL, 0,
                                               NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    UBYTE wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    UBYTE wifi_power_mode = WIFI_POWER_MODE_OFF;

    /* Valid URI without MAC - Disconnect from WiFi Access Point */
    test_param = request_params;
    wifi_device_handle = 101;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE,&wifi_device_handle);
    wifi_power_mode = WIFI_POWER_MODE_ON;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE,&wifi_power_mode);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - Disconnect from WiFi Access Point */

    test_param = request_params;
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CONNECT_NW_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CONNECT_NW_URI);
    wifi_device_handle = 101;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE,&wifi_device_handle);
    wifi_power_mode = WIFI_POWER_MODE_ON;
    Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE,&wifi_power_mode);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI - Cancel WPS Registration */
    test_param.path = REF_DEVICES_SETTINGS_WIFI_CANCEL_WPS_REGISTRATION_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_CANCEL_WPS_REGISTRATION_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_GET_NETWORK_WIFI_ACCESSPOINTS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_NETWORK_WIFI_ACCESSPOINTS_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_NETWORK_WIFI_ACCESSPOINTS_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTINGS_NETWORK_WIFI_ACCESSPOINTS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_NETWORK_WIFI_ACCESSPOINTS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);

    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_GET_NETWORK_WIFI(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_NETWORK_WIFI_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_NETWORK_WIFI_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param = request_params;
    test_param.path = REF_DEVICES_SETTINGS_NETWORK_WIFI_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_NETWORK_WIFI_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}


void Test_REF_DEVICES_SETTING_GET_NETWORK(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_NETWORK_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_NETWORK_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTINGS_NETWORK_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_NETWORK_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);

    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}

#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
static void FillSupportedSpeeds()
{
    static const struct vws_cfg_element supported_playback_speeds_cfg = {
                                                                            VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_SECTION,
                                                                            VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_NAME,
                                                                            VWS_CFG_EL_TYPE_STRING,
                                                                            f_supported_playback_speeds
                                                                          };
    f_FillSupportedSpeeds_status = VWS_CMN_ReadConfiguration(VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_FILE,
                                              &supported_playback_speeds_cfg,
                                              1);

    TEST_PRINT(("[0x%x]",f_FillSupportedSpeeds_status));
}

void Test_REF_DEVICES_SETTING_NAME_DISPLAY(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTING_DISPLAY_VALID_URI,
                                               strlen(REF_DEVICES_SETTING_DISPLAY_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    char tmp_payload_pass[255] = {0};
    char tmp_payload_test[255] = {0};

    /* 1. set display name*/
    test_param = request_params;
    sprintf(test_param.method,"%s","PUT");
    test_param.query = NULL;
    test_param.query_length = 0;
    sprintf(tmp_payload_pass, REF_DEVICES_SETTING_DISPLAY_NAME_FORMAT_PAYLOAD_VALID, STB_DISPLAY_NAME_VALID);
    test_param.payload= tmp_payload_pass;
    test_param.payload_length = strlen(tmp_payload_pass);
    test_param.path = REF_DEVICES_SETTING_DISPLAY_VALID_URI;
    test_param.path_length= strlen(REF_DEVICES_SETTING_DISPLAY_VALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
    CU_ASSERT_EQUAL(http_status_code,200);
#else
    CU_ASSERT_EQUAL(http_status_code,403);
    sprintf(tmp_payload_pass, REF_DEVICES_SETTING_DISPLAY_NAME_FORMAT_PAYLOAD_VALID, "");
#endif
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* 2. Unsupported method */
    sprintf(test_param.method,"%s","PATCH");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* 3.1 Invalid payload : wrong item name */
    sprintf(test_param.method,"%s","PUT");
    sprintf(tmp_payload_test, REF_DEVICES_SETTING_DISPLAY_NAME_FORMAT_PAYLOAD_INVALID, STB_DISPLAY_NAME_VALID);
    test_param.payload= tmp_payload_test;
    test_param.payload_length = strlen(tmp_payload_test);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* 3.2 Invalid payload : invalid item value */
    sprintf(test_param.method,"%s","PUT");
    sprintf(tmp_payload_test, REF_DEVICES_SETTING_DISPLAY_NAME_FORMAT_PAYLOAD_VALID, STB_DISPLAY_NAME_INVALID);
    test_param.payload= tmp_payload_test;
    test_param.payload_length = strlen(tmp_payload_test);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]\n",http_status_code));
    resetCallbackDefaults();

    /* 4. Valid uri as per set in step 2 */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    TEST_PRINT(("[%s]", f_SPCallback_respBuffer));
    resetCallbackDefaults();

    /* 5. Invalid uri */
    test_param = request_params;
    test_param.path = REF_DEVICES_SETTING_DISPLAY_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_DISPLAY_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

}

void Test_REF_DEVICES_SETTING_NAME_USERBAND(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_USERBANDS_INVALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_USERBANDS_INVALID_URI),
                                               NULL, 0, NULL, 0,
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Invalid URI */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI */
    test_param.path = REF_DEVICES_SETTINGS_USERBANDS_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_USERBANDS_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid Method */
    sprintf(test_param.method,"%s","XYZ");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI & Payload */
    test_param.path = REF_DEVICES_SETTINGS_USERBANDS_UPDATE_INVALID_URI;
    test_param.payload = REF_DEVICES_SETTINGS_USERBANDS_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_USERBANDS_VALID_PAYLOAD);
    sprintf(test_param.method,"%s","PUT");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Payload */
    test_param.path = REF_DEVICES_SETTINGS_USERBANDS_UPDATE_URI;
    test_param.payload = REF_DEVICES_SETTINGS_USERBANDS_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_USERBANDS_VALID_PAYLOAD);
    sprintf(test_param.method,"%s","PUT");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload */
    test_param.payload = REF_DEVICES_SETTINGS_USERBANDS_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_USERBANDS_INVALID_PAYLOAD_1);
    sprintf(test_param.method,"%s","PUT");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload */
    test_param.payload = REF_DEVICES_SETTINGS_USERBANDS_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_USERBANDS_INVALID_PAYLOAD_2);
    sprintf(test_param.method,"%s","PUT");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & Invalid Payload */
    test_param.payload = NULL;
    test_param.payload_length = 0;
    sprintf(test_param.method,"%s","PUT");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_NETWORK_PREFERENCE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_URI,
                                               strlen(REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    if(200 == http_status_code)
    {
        /* data validation, comparing with ethernet because in mock ethernet was set */
        CU_ASSERT_STRING_EQUAL(f_SPCallback_respBuffer,"{\"networkPreference\":\"ethernet\"}");
    }
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTING_NETWORK_PREFERENCE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_NETWORK_PREFERENCE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Unsupported method */
    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
void Test_REF_DEVICES_SETTING_NETWORK_PREFERENCE_PUT(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT",REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_URI,
                                               strlen(REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_PAYLOAD_1,
                                               strlen(REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_PAYLOAD_1),
                                               (void *)mydata,
                                               SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    test_param.payload = REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    test_param.path = REF_DEVICES_SETTING_NETWORK_PREFERENCE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_NETWORK_PREFERENCE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    test_param.path = REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTING_NETWORK_PREFERENCE_VALID_URI);
    test_param.payload = REF_DEVICES_SETTING_NETWORK_PREFERENCE_INVALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_NETWORK_PREFERENCE_INVALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}
#endif
void Test_REF_DEVICES_SETTING_ACTIVE_LNB_MODE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET",
                          REF_DEVICES_SETTINGS_LNB_MODE_GET_VALID_URI,
                          strlen(REF_DEVICES_SETTINGS_LNB_MODE_GET_VALID_URI),
                          NULL, 0, NULL, 0,
                          (void *)mydata, SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTINGS_LNB_MODE_GET_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_LNB_MODE_GET_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid method*/
    test_param = request_params;
    sprintf(test_param.method,"%s","XYZ");
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,405);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_DEVICE_MODE(void)
{
     VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_DEVICE_MODE_URI,
                                               strlen(REF_DEVICES_SETTINGS_DEVICE_MODE_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTINGS_DEVICE_MODE_VALID_PAYLOAD_1,
                                               strlen(REF_DEVICES_SETTINGS_DEVICE_MODE_VALID_PAYLOAD_1),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri & payload */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTINGS_DEVICE_MODE_VALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEVICE_MODE_VALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & invalid payload */
    test_param.payload = REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_4;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_4);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_5;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_PAYLOAD_5);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_DEVICE_MODE_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

#ifdef FEATURE_BMAIL
void Test_REF_DEVICES_BMAILMESSAGES_GET(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", (uint8_t *)REF_DEVICES_BMAILMESSAGES_VALID_URI,
                                               strlen(REF_DEVICES_BMAILMESSAGES_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = (uint8_t *)REF_DEVICES_BMAILMESSAGES_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_BMAILMESSAGES_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_BMAILMESSAGES_DELETE_BMAIL_ID(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "DELETE", (uint8_t *)REF_DEVICES_BMAILMESSAGES_BMAIL_ID_VALID_URI,
                                               strlen(REF_DEVICES_BMAILMESSAGES_BMAIL_ID_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = (uint8_t *)REF_DEVICES_BMAILMESSAGES_BMAIL_ID_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_BMAILMESSAGES_BMAIL_ID_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = (uint8_t *)REF_DEVICES_BMAILMESSAGES_BMAIL_ID_INVALID_URI_1;
    test_param.path_length = strlen(REF_DEVICES_BMAILMESSAGES_BMAIL_ID_INVALID_URI_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_BMAILMESSAGES_UPDATE_BMAIL_ID(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", (uint8_t *)REF_DEVICES_BMAILMESSAGES_BMAIL_ID_VALID_URI,
                                               strlen(REF_DEVICES_BMAILMESSAGES_BMAIL_ID_VALID_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI & valid Payload */
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_BMAILMESSAGES_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_BMAILMESSAGES_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid URI & valid Payload */
    test_param = request_params;
    test_param.path = (uint8_t *)REF_DEVICES_BMAILMESSAGES_BMAIL_ID_INVALID_URI;
    test_param.payload = (uint8_t *)REF_DEVICES_BMAILMESSAGES_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_BMAILMESSAGES_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload */
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_BMAILMESSAGES_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_BMAILMESSAGES_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload */
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_BMAILMESSAGES_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_BMAILMESSAGES_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload */
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_BMAILMESSAGES_INVALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_BMAILMESSAGES_INVALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}
#endif

void Test_REF_DEVICES_ME_SETTINGS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_ME_SETTINGS_URI,
                                               strlen(REF_DEVICES_ME_SETTINGS_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri */
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Invalid uri*/
    test_param.path = REF_DEVICES_ME_SETTINGS_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_ME_SETTINGS_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTINGS_SIGNAL_MONITOR(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "POST", REF_DEVICES_SETTINGS_SIGNAL_MONITOR_START_URI,
                                               strlen(REF_DEVICES_SETTINGS_SIGNAL_MONITOR_START_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Start Valid URI & Invalid Payload */
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_SIGNAL_MONITOR_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_SIGNAL_MONITOR_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_SIGNAL_MONITOR_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_SIGNAL_MONITOR_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_SIGNAL_MONITOR_INVALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_SIGNAL_MONITOR_INVALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Start Invalid URI & Valid Payload */
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_SIGNAL_MONITOR_START_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_SIGNAL_MONITOR_START_INVALID_URI);
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_SIGNAL_MONITOR_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_SIGNAL_MONITOR_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Start Valid URI & Valid Payload */
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_SIGNAL_MONITOR_VALID_PAYLOAD;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_SIGNAL_MONITOR_VALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Stop Invalid URI */
    test_param = request_params;
    sprintf(test_param.method,"%s","DELETE");
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_SIGNAL_MONITOR_STOP_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_SIGNAL_MONITOR_STOP_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Start Invalid URI */
    test_param.path = (uint8_t *)REF_DEVICES_SETTINGS_SIGNAL_MONITOR_STOP_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_SIGNAL_MONITOR_STOP_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_ME_SETTINGS_FRONTPANEL(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", (uint8_t *)REF_DEVICES_SETTINGS_FRONTPANEL_URL,
                                               strlen(REF_DEVICES_SETTINGS_FRONTPANEL_URL),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid URI & valid Payload 1*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & valid Payload 2*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & valid Payload 3*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & valid Payload 4*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_4;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_4);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & valid Payload 5*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_5;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_5);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

#ifdef FP_LED_BREATH_SUPPORT
    /* Valid URI & valid Payload 6*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_6;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_6);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid URI & valid Payload 7*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_7;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_VALID_PAYLOAD_7);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
#endif

    /* valid URI & invalid Payload 1*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 2*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 3*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 4*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_4;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_4);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 5*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_5;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_5);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

#ifdef FP_LED_BREATH_SUPPORT
    /* valid URI & invalid Payload 6*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_6;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_6);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 7*/
    test_param = request_params;
    test_param.payload = (uint8_t *)REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_7;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_FP_INVALID_PAYLOAD_7);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
#endif
}

void Test_REF_DEVICES_SETTING_NAME_PVR_SETTINGS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_PVRSETTINGS_PUT_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_PVRSETTINGS_PUT_VALID_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTINGS_PVRSETTINGS_VALID_PAYLOAD_1,
                                               strlen(REF_DEVICES_SETTINGS_PVRSETTINGS_VALID_PAYLOAD_1),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri & payload 1*/
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & payload 2*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_PVRSETTINGS_VALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_PVRSETTINGS_VALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & payload 3*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_PVRSETTINGS_VALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_PVRSETTINGS_VALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 1*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_PVRSETTINGS_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_PVRSETTINGS_GET_VALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 2*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_PVRSETTINGS_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_PVRSETTINGS_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();


    /* valid URI & valid Payload */
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = REF_DEVICES_SETTINGS_PVRSETTINGS_GET_VALID_URI;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_PVRSETTINGS_GET_VALID_URI);
    test_param.payload = NULL;
    test_param.payload_length = 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

void Test_REF_DEVICES_SETTING_NAME_STANDBY_SETTINGS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_STANDBY_SETTINGS_PUT_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_STANDBY_SETTINGS_PUT_VALID_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTINGS_STANDBY_SETTINGS_VALID_PAYLOAD_1,
                                               strlen(REF_DEVICES_SETTINGS_STANDBY_SETTINGS_VALID_PAYLOAD_1),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri & payload 1*/
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & payload 2*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_STANDBY_SETTINGS_VALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_STANDBY_SETTINGS_VALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 1*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_STANDBY_SETTINGS_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_STANDBY_SETTINGS_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 2*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_STANDBY_SETTINGS_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_STANDBY_SETTINGS_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();


    /* valid URI & valid Payload */
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = REF_DEVICES_SETTINGS_STANDBY_SETTINGS_GET_VALID_URI;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_STANDBY_SETTINGS_GET_VALID_URI);
    test_param.payload = NULL;
    test_param.payload_length = 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}

#ifdef FEATURE_WIFI_AP_SUPPORT
void Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS(void)
{
        VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_URI,
                                                   strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_URI),
                                                    NULL, 0,
                                                    NULL, 0,
                                                    (void *)mydata,
                                                    SPCallback};
        VWSS_SP_REQUEST_PARAMS test_param = {{0}};

        test_param = request_params;
        CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
        CU_ASSERT_EQUAL(http_status_code,200);
        TEST_PRINT(("[%d]",http_status_code));
        resetCallbackDefaults();

        /* Invalid uri */
        test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_INVALID_URI;
        test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_INVALID_URI);
        CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
        CU_ASSERT_EQUAL(http_status_code,404);

        TEST_PRINT(("[%d]",http_status_code));
        resetCallbackDefaults();
    }
void Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAMS(void)
{
        VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI,
                                                   strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI),
                                                    NULL, 0,
                                                    NULL, 0,
                                                    (void *)mydata,
                                                    SPCallback};
        VWSS_SP_REQUEST_PARAMS test_param = {{0}};
        test_param = request_params;
        CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
        CU_ASSERT_EQUAL(http_status_code,200);
        TEST_PRINT(("[%d]",http_status_code));
        resetCallbackDefaults();

        /* Invalid uri */
        test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_INVALID_URI;
        test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_INVALID_URI);
        CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
        CU_ASSERT_EQUAL(http_status_code,404);
        TEST_PRINT(("[%d]",http_status_code));
        resetCallbackDefaults();
    }
void Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_PUT(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT",REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_URI,
                                               strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_VALID_PAYLOAD_1,
                                               strlen(REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_VALID_PAYLOAD_1),
                                               (void *)mydata,
                                               SPCallback};
   VWSS_SP_REQUEST_PARAMS test_param = {{0}};
   test_param = request_params;
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,200);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();

   //Access point operating status PUT request with Valid Payload
   test_param.payload = REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_VALID_PAYLOAD_2;
   test_param.payload_length = strlen(REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_VALID_PAYLOAD_2);
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,200);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();

   // InValid URI  Access point operating status PUT request
   test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_INVALID_URI;
   test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_INVALID_URI);
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,404);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();

   // InValid Payload - Access point operating status PUT request
   test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_URI;
   test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPSTATUS_URI);
   test_param.payload = REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_INVALID_PAYLOAD;
   test_param.payload_length = strlen(REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_INVALID_PAYLOAD);
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,400);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();
}
void Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAMS_PUT(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT",REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI,
                                               strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_VALID_PAYLOAD,
                                               strlen(REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_VALID_PAYLOAD),
                                               (void *)mydata,
                                               SPCallback};
   VWSS_SP_REQUEST_PARAMS test_param = {{0}};
   test_param = request_params;
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,200);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();

   test_param.payload = REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_VALID_PAYLOAD1;
   test_param.payload_length = strlen(REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_VALID_PAYLOAD1);
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,200);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();

   test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_INVALID_URI;
   test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_INVALID_URI);
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,404);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();

   test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_INVALID_URI;
   test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_INVALID_URI);
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,404);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();

   test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI;
   test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI);
   test_param.payload = REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD;
   test_param.payload_length = strlen(REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD);
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,400);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();

   test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI;
   test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI);
   test_param.payload = REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD1;
   test_param.payload_length = strlen(REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD1);
   CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
   CU_ASSERT_EQUAL(http_status_code,400);
   TEST_PRINT(("[%d]",http_status_code));
   resetCallbackDefaults();

    test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI);
    test_param.payload = REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD2;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

test_param.path = REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI;
test_param.path_length = strlen(REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIG_PARAMS_URI);
test_param.payload = REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD3;
test_param.payload_length = strlen(REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAM_INVALID_PAYLOAD3);
CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
CU_ASSERT_EQUAL(http_status_code,400);
TEST_PRINT(("[%d]",http_status_code));
resetCallbackDefaults();
}
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
void Test_REF_DEVICES_SETTING_DHCPSERVER(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "GET", REF_DEVICES_SETTINGS_DHCP_SERVER_URI,
                                               strlen(REF_DEVICES_SETTINGS_DHCP_SERVER_URI),
                                                NULL, 0,
                                                NULL, 0,
                                                (void *)mydata,
                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    test_param.path = REF_DEVICES_SETTINGS_DHCP_SERVER_INVALID_URI;
    test_param.path_length = strlen(REF_DEVICES_SETTINGS_DHCP_SERVER_INVALID_URI);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}
void Test_REF_DEVICES_SETTING_DHCPSERVER_PUT(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT",REF_DEVICES_SETTINGS_DHCP_SERVER_URI,
                                               strlen(REF_DEVICES_SETTINGS_DHCP_SERVER_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTING_DHCP_SERVER_STATUS_VALID_PAYLOAD,
                                               strlen(REF_DEVICES_SETTING_DHCP_SERVER_STATUS_VALID_PAYLOAD),
                                               (void *)mydata,
                                               SPCallback};
    VWSS_SP_REQUEST_PARAMS test_param = {{0}};
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    test_param.payload = REF_DEVICES_SETTING_DHCP_SERVER_STATUS_VALID_PAYLOAD1;
    test_param.payload_length = strlen(REF_DEVICES_SETTING_DHCP_SERVER_STATUS_VALID_PAYLOAD1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    test_param.path = REF_DEVICES_SETTING_DHCP_SERVER_STATUS_INVALID_PAYLOAD;
    test_param.path_length = strlen(REF_DEVICES_SETTING_DHCP_SERVER_STATUS_INVALID_PAYLOAD);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
    test_param.path = REF_DEVICES_SETTING_DHCP_SERVER_STATUS_INVALID_PAYLOAD1;
    test_param.path_length = strlen(REF_DEVICES_SETTING_DHCP_SERVER_STATUS_INVALID_PAYLOAD1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,404);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}
#endif

void Test_REF_DEVICES_SETTING_NAME_DEPLOYMENT_MODE(void)
{
    VWSS_SP_REQUEST_PARAMS request_params =  { "PUT", REF_DEVICES_SETTINGS_DEPLOYMENTMODE_PUT_VALID_URI,
                                               strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_PUT_VALID_URI),
                                               NULL, 0,
                                               REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_1,
                                               strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_1),
                                               (void *)mydata,
                                               SPCallback};

    VWSS_SP_REQUEST_PARAMS test_param = {{0}};

    /* Valid uri & payload 1*/
    test_param = request_params;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & valid Payload */
    test_param = request_params;
    sprintf(test_param.method,"%s","GET");
    test_param.payload = REF_DEVICES_SETTINGS_DEPLOYMENTMODE_GET_VALID_URI;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_GET_VALID_URI);
    test_param.payload = NULL;
    test_param.payload_length = 0;
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();


    /* Valid uri & payload 2*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & payload 3*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* Valid uri & payload 4*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_4;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_VALID_PAYLOAD_4);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,200);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 1*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_1;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_1);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 2*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_2;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_2);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();

    /* valid URI & invalid Payload 3*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_3;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_3);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,400);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();


    /* valid URI & invalid Payload 5*/
    test_param = request_params;
    test_param.payload = REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_5;
    test_param.payload_length = strlen(REF_DEVICES_SETTINGS_DEPLOYMENTMODE_INVALID_PAYLOAD_5);
    CU_ASSERT_TRUE(SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Devices_ProcessRequest(&test_param)));
    CU_ASSERT_EQUAL(http_status_code,500);
    TEST_PRINT(("[%d]",http_status_code));
    resetCallbackDefaults();
}


