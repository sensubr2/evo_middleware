/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :
*  File Name           :  LoggingServiceDefines.h
*  Author              :  Rajath Pai, Ruchi Gupta
*  Originated          :
*
*  Description         :  Values and properties required across the
*                         logging service component are defined here.
*
******************************************************************************/

#ifndef LOGGINGSERVICE_DEFINES_H_
#define LOGGINGSERVICE_DEFINES_H_

#ifndef DISABLE_CMAF_LOGS
#define TEST_ENABLED
#endif

// DBus interface of AFM for logging third party APP info
const static QString AFM_LOGGER_DBUS_NAME = "/AfmLoggingService";
const static QString AFM_LOGGER_DBUS_PATH = "cisco.afm";

// DBus interface
static const QString LOGGER_DBUS_NAME = "cisco.logger";
static const QString LOGGER_DBUS_PATH = "/cisco/logger";

// DBus adaptors
static const QString LOGGER_ADAPTOR_DBUS_NAME = "cisco.ib.loggingService";
static const QString LOGGER_ADAPTOR_DBUS_PATH = "/cisco/ib/loggingService";

#define LOGGING_CONFIGURATION_FILE_PATH "/NDS/config/loggingConfigurations.json"

// Time interval to "cache" logs
#ifndef ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC
#define ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC (5*60*1000)
#endif

// Time interval for "Heartbeat" log - set as 5 minutes.
#ifndef ANALYTICS_LOGGER_HEARTBEAT_TIME_INTERVAL_IN_MSEC
#define ANALYTICS_LOGGER_HEARTBEAT_TIME_INTERVAL_IN_MSEC (5*60*1000)
#endif

// Number of retries to "upload" the logs
#ifndef ANALYTICS_LOGGER_MAX_RETRY_ATTEMPTS
#define ANALYTICS_LOGGER_MAX_RETRY_ATTEMPTS (3)
#endif

#define CER_CONFIG_URL "http://localhost:8081/clienteventreporter/config"

#define CER_REPORT_URL "http://localhost:8081/clienteventreporter/report"

#define STB_REF_BASE_URL "http://localhost:8081"

#define DEVICES_ME_SETTINGS_NETWORK_URL "/devices/me/settings/network/"

#define TOKEN_EXCHANGE_URL "http://localhost:8081/oauth2/token"

#define RF_CONNECTIONS_URL "http://localhost:8081/devices/me/settings/rfConnectionType"

#define DEVICE_STATUS_URL "http://localhost:8081/devices/me/deviceStatus"

#define ISO_8601_DATE_TIME_STRING_FORMAT "yyyy-MM-dd'T'hh:mm:ss.zzzZ"

#ifdef ENABLE_CONVIVA
#define CONVIVA_BUFSIZE 1024
#define CONVIVA_QUERY_PARAM_NAME_SEP "?"
#define CONVIVA_QUERY_PARAM_VAL_SEP "="
#define CONVIVA_QUERY_PARAM_WIFI_INFO_NAME "includeWifiInfo"
#define CONVIVA_QUERY_PARAM_WIFI_INFO_VAL "true"
#define PLAYSESSIONS_URL "/ctap/r1.3.0/devices/me/playSessions"
#define CONTENTINSTANCES_URL "/ctap/r1.3.0/contentInstances/"
#define SHARED_ASSET_URL "/ctap/r1.6.0/shared/asset/"
#define DEVICES_ME_STATUS_URL "/devices/me/deviceStatus"
#endif

// DEVICE_SETTINGS_POST_ENDPOINT is used when deviceModel info needs to be
// updated in UPM via CTAP.
#define DEVICE_SETTINGS_POST_ENDPOINT "http://localhost:8081/ctap/r1.3.0/devices/me/settings"

#define DEVICES_SETTINGS_ME_DEPLOYMENTMODE "/devices/me/settings/deploymentMode"

// Fatal error info log length
#define FATAL_ERROR_LOG_LEN 10

// Third Party APP Name Field & length
#define APP_NAME_FIELD "#appName="
#define APP_NAME_FIELD_LEN  9

// used in OTT App launch event processing
#define SERVICE_ID_FIELD "#serviceId="
#define SERVICE_ID_FIELD_LEN  11

// In case of empty manufactureId, modelId & hardwareRevision recieved
// for ref Query "devices/me/deviceStatus", retrying the query and the
// Maximum number is defined as 3.
#define DEVICE_STATUS_RETRY_MAX 3

// Prefix for manufactureId, modelId & hardwareRevision
#define DEVICE_INFO_PREFIX "0X"

#define ZERO_VALUE_STRING "0"

#define HTTP_STATUS_429 429

#define HTTP_STATUS_500 500

#define HTTP_STATUS_501 501

#define HTTP_STATUS_503 503

// Custom header used for tracking payloads in Wynk and Sensara CER flows.
#define SYNAMEDIA_CUSTOM_HEADER_NAME "SynamediaHeader"

// Separator used when creating the custom header for Wynk and Sensara.
static const QString CUSTOM_HEADER_SEPARATOR = "^_^";

/** WYNK DEFINES START **/
#define WYNK_EVENTS_UPLOAD_URL_DEV "https://events.airtel.tv/tv/events/v1/event?appId=LINUXBOX"
#define WYNK_EVENTS_UPLOAD_URL_PRODUCTION "https://events.airtel.tv/tv/events/v1/event?appId=SDK&dt=STB&os=LINUX"
#define WYNK_NON_CRITICAL_EVENT_UPLOAD_INTERVAL 120
#define WYNK_PLAYER_STATUS_INTERVAL 60
// sId|deviceType|platform|osVersion|appVerCode|appVerName
#define WYNK_EXPECTED_NO_OF_FIELDS_IN_X_ATV_DID 6
/* Initial buffer time = time taken from player loaded to first frame playing.
 * Click to play time = initial buffer time + streaming api resp time.
 * Since the latter is not accurate for the moment, this below overhead is
 * added to the calculation of click_to_play time.
 */
#define WYNK_CLICK_TO_PLAY_EXPECTED_OVERHEAD_IN_MS 300
// Network quality bands defined by Airtel.
#define WYNK_BW_LEVEL_AWFUL 20
#define WYNK_BW_LEVEL_INDIAN_POOR 50
#define WYNK_BW_LEVEL_POOR 150
#define WYNK_BW_LEVEL_MODERATE 550
#define WYNK_BW_LEVEL_GOOD 2000
#define WYNK_CUSTOM_HEADER_OBJECT_KEY "eventHeaders"
#define WYNK_MAX_NO_OF_PAYLOADS_FOR_RESEND 20
/** WYNK DEFINES END **/

/** SENSARA DEFINES START **/

/* Hostname is stored in CTAP and sent from QML through the "notifySensaraTpTokenChanged"
 * method. "https://api.sensara.co" is an example.
 * The final URL is created by appending the hostname with the required endpoint.
 */
#define SENSARA_CHANNEL_SWITCH_ENDPOINT "/api/v5/user/channel_switch"
#define SENSARA_SWITCH_OUT_ENDPOINT "/api/v4/user/switch_out"
#define SENSARA_FAV_EVENTS_ENDPOINT "/api/v4/user/favorites"
#define SENSARA_HEARTBEAT_ENDPOINT "/api/v4/user/heartbeat"

#define SENSARA_ITEM_TYPE_FOR_FAV_EVENTS "channel_name"
#define SENSARA_METHOD_VALUE_FOR_DEL_FAV_EVENT "DEL"

#define SENSARA_HEARTBEAT_TIME_INTERVAL_IN_MSEC (5*60*1000)

#define SENSARA_MAX_NUMBER_OF_RETRY_ATTEMPTS 3

static const QString SENSARA_EVENT_NAME_FOR_CHANNEL_SWITCH = "SWITCH_IN";
static const QString SENSARA_EVENT_NAME_FOR_SWITCH_OUT = "SWITCH_OUT";
static const QString SENSARA_EVENT_NAME_FOR_ADD_FAV = "FAVOURITE_ADDED";
static const QString SENSARA_EVENT_NAME_FOR_DEL_FAV = "FAVOURITE_DELETED";
static const QString SENSARA_EVENT_NAME_FOR_HEARTBEAT = "HEARTBEAT";

// First element of retry list is 0 since retry attempt value used to access the list starts from 1.
static const qint32 SENSARA_RETRY_INTERVAL_LIST[SENSARA_MAX_NUMBER_OF_RETRY_ATTEMPTS+1] = {0, 5, 15, 45};

/** SENSARA DEFINES END **/

namespace LoggingServiceEnums
{
    const QString TMP_STORAGE_PATH = "/tmp/logger/";
    const QString LOG_EXTENSION_FORMAT = ".gz";
    const QString VWS_CONFIG_FILE_PATH = "NDS/config/vws.cfg";
    const QString SSL_CERTIFICATE_PATH = "/NDS/ssl/cert.pem";
#ifdef ENABLE_CLARISSA
    const QString CCL_PROXY_CONFIG_FILE_PATH = "/NDS/config/cclproxy.json";
#endif
#ifdef TEST_ENABLED
    const QString GET_DEVICE_RESPONSE_STORAGE_PATH
                                        = "/NDS/device_response.txt";
    const QString GET_DEVICE_STATUS_RESPONSE_STORAGE_PATH
                                        = "/NDS/settings_response.txt";
    const QString GET_CER_CONFIG_RESPONSE_STORAGE_PATH
                                        = "/NDS/cer_config_response.txt";
    const QString POST_RESPONSE_STORAGE_PATH
                                        = "/NDS/post_response.txt";
    const QString POST_SETTINGS_PAYLOAD_STORAGE_PATH
                                        = "/NDS/deviceModelPayload.txt";
#endif
#ifdef ENABLE_CONVIVA
    const QString CONVIVA_CONFIG_FILE_PATH = "NDS/config/conviva.cfg";
#endif
    typedef enum
    {
        STATE_IDLE,
        STATE_CONNECTED,
        STATE_DISCONNECTED
    } eLOGGING_Service_State;

   typedef enum _eLOGGING_Event_Type
    {
        STORE,
        UPLOAD
    } eLOGGING_Event_Type;

#ifdef ENABLE_DAI_LOGGING
    typedef enum
    {
        STATE_UNDEF,
        STATE_INIT_SUCCESS,
        STATE_NETWORK_STATUS_CONNECTED,
        STATE_IDENTITY_SUCCESS,
        STATE_CREDENTIALS_SUCCESS,
        STATE_UPLOAD_RECORD_SUCCESS
    } eAWS_Client_State;

#define AWS_CLIENT_DATE_TIME_FORMAT "MM/dd/yyyy, hh:mm:ss"
#define AWS_CLIENT_ERROR_RESPONSE_CODE_REDIRECT (300)
#define AWS_CLIENT_ERROR_RESPONSE_CODE_CLIENT_ERROR (400)
#define AWS_CLIENT_ERROR_RESPONSE_CODE_SERVER_ERROR (500)

#define AWS_CLIENT_S3_BUCKET_URL \
       "http://dai-client-report-vpciris-impressions.s3-eu-west-1.amazonaws.com/configuration.txt"

#define AWS_CLIENT_CONNECTION_TIMEOUT_MILLI_SECONDS (30000)

#define STACK_OUTPUTS "stack_outputs"
#define DELIVERY_STREAM "DeliverystreamName"
#define IDENTITY_POOL_ID "CognitoIdentityPoolID"
#define REGION "region"
#define AWS_LOGGING_CLIENT_THREAD_DELAY 10000
#define EMPTY_STRING ""
#define AWS_CLIENT_CREDENTIALS_EXPIRATION_TIME_BUFFER 5000

#endif

}

#endif /* LOGGINGSERVICE_DEFINES_H_ */
