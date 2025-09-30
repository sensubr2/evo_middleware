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

#define MAX_JSPA_REQUEST_PROPERTY_LIST      (7)
#define MAX_JSPA_STBINFO_PROPERTY_LIST      (10)
#define MAX_JSPA_HDMIINFO_PROPERTY_LIST     (5)
#define MAX_JSPA_AUDIO_PROPERTY_LIST        (4)
#define MAX_JSPA_VIDEO_PROPERTY_LIST        (4)
#ifndef FEATURE_IVG
#define MAX_JSPA_CARDINFO_PROPERTY_LIST     (12)
#else
#define MAX_JSPA_CARDINFO_PROPERTY_LIST     (14)
#endif /* FEATURE_IVG */
#define MAX_JSPA_NETWORKINFO_PROPERTY_LIST  (5)
#define MAX_JSPA_ACTIVE_SYSTEM_CONTEXTINFO_PROPERTY_LIST  (5)
#define MAX_JSPA_SYNOPSIS_LENGTH            255
#define MAX_JSPA_PLAYERSTATE_ITEM_LENGTH    25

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
#define JSPA_QUERY_DEVICE_CARDINFO          ("/jspa/query/cardInfo")
#define JSPA_QUERY_DEVICE_ACTSYSCTXINFO     ("/jspa/query/activeSystemContextInfo")
#define JSPA_QUERY_DEVICE_NETWORKINFO       ("/jspa/query/networkInfo")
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

#define JSON_FIELD_MODEL_NAME                       "modelName"
#define JSON_FIELD_HARDWARE_VERSION                 "hardwareVersion"
#define JSON_FIELD_SERIAL_NO                        "serialNo"
#define JSON_FIELD_CHIPSET_ID                       "chipsetId"
#define JSON_FIELD_SOFTWARE_VERSION                 "softwareVersion"
#define JSON_FIELD_LAST_SWUPDATE_DATE               "lastSWUpdateDate"
#define JSON_FIELD_PREFERRED_HD_RESOLUTION          "preferredHDResolution"
#define JSON_FIELD_MANUFACTURER_NAME                "manufacturerName"
#define JSON_FIELD_COUNTRY                          "country"
#define JSON_FIELD_REGION                           "region"

#define JSON_FIELD_HDMI_AUDIO_OUTPUT                "hdmiAudioOutput"
#define JSON_FIELD_SPDIF_AUDIO_OUTPUT               "spdifAudioOutput"
#define JSON_FIELD_HDMI_AUDIO_DELAY                 "hdmiAudioDelay"
#define JSON_FIELD_SPDIF_AUDIO_DELAY                "spdifAudioDelay"

/* Card Info */
#define JSON_FIELD_CARD_INFO_CARD_ID                "cardID"
#define JSON_FIELD_CARD_INFO_SUBSCRIBER_ID          "subscriberID"
#define JSON_FIELD_CARD_INFO_CARD_CHECK_DIGIT       "cardCheckDigit"
#define JSON_FIELD_CARD_INFO_CARD_TYPE              "cardType"
#define JSON_FIELD_CARD_INFO_IS_AUTHORISED          "isAuthorised"
#define JSON_FIELD_CARD_INFO_IS_PAIRED              "isPaired"
#define JSON_FIELD_CARD_INFO_PERSONAL_BITS          "personalBits"
#define JSON_FIELD_CARD_INFO_CARD_STATUS            "cardStatus"
#define JSON_FIELD_CARD_INFO_MESSAGE_TYPE           "messageType"
#ifdef FEATURE_IVG
#define JSON_FIELD_CARD_INFO_REG_TEL_NUM            "registeredTelephoneNumber"
#define JSON_FIELD_CARD_INFO_CUSTOMER_ID            "customerID"
#endif /* FEATURE_IVG */

/* PIN Info */
#define JSON_FIELD_PIN_INFO_TRIES_LEFT              "triesLeft"
#define JSON_FIELD_PIN_INFO_IS_PIN_ENABLED          "isPinEnabled"
#define JSON_FIELD_PIN_INFO_TIME_LEFT               "timeLeft"

/* Network Info */
#define JSON_FIELD_NETWORK_INFO_IP_ADDRESS             "ipAddress"
#define JSON_FIELD_NETWORK_INFO_IP_SUBNET_MASK         "ipSubnetMask"
#define JSON_FIELD_NETWORK_INFO_DEFAULT_GATEWAY        "defaultGateway"
#define JSON_FIELD_NETWORK_INFO_PRIMARY_DNS_SERVER     "primaryDnsServer"
#define JSON_FIELD_NETWORK_INFO_SECONDARY_DNS_SERVER   "secondaryDnsServer"

/* Active System Context Info */
#define JSON_FIELD_ACT_SYS_CONXT_USER_PROFILE_ID       "userProfileId"
#define JSON_FIELD_ACT_SYS_CONXT_ITEM_TYPE             "itemType"
#define JSON_FIELD_ACT_SYS_CONXT_SERVICE_ID            "serviceId"
#define JSON_FIELD_ACT_SYS_CONXT_CONTENT_ID            "contentId"
#define JSON_FIELD_ACT_SYS_CONXT_CONTENT_INSTANCE_ID   "contentInstanceId"
#define JSON_FIELD_ACT_SYS_CONXT_URI                   "uri"

#define JSON_FIELD_HDCP_STATE                       "hdcpState"
#define JSON_FIELD_HDMI_CONNECTION_STATE            "hdmiConnectionState"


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

/******************************************************************************
 *  Function Name : VWSS_SP_JSPA_Init
 *****************************************************************************/
 /*!
 *  \brief          An interface to initialize JSPA Service Provider.
 *
 *  \param[IN]      None
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None
 *
 *  \post           JSPA Threads and Event Queues are initialized
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_JSPA_Init(void);

/******************************************************************************
 *  Function Name : VWSS_SP_JSPA_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process JSPA request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_JSPA_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : SP_JSPA_PostInternalServerError
 *****************************************************************************/
 /*!
 *  \brief          An interface to post internal server error response to caller
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         void
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The failure sent as a JSON response
 *
 *****************************************************************************/
void SP_JSPA_PostInternalServerError(VWSS_SP_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : SP_JSPA_PostNotFoundError
 *****************************************************************************/
 /*!
 *  \brief          An interface to post not found error response to caller
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         void
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The failure sent as a JSON response
 *
 *****************************************************************************/
void SP_JSPA_PostNotFoundError(VWSS_SP_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetSTBInfo
 *****************************************************************************/
 /*!
 *  \brief          An interface to get STB Info and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetSTBInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                        VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetCardInfo
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Card Info and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetCardInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                        VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetNetworkInfo
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Network Info and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetNetworkInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                        VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetActiveContextInfo
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Active System Context Info
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetActiveContextInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                        VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetHDMIInfo
 *****************************************************************************/
 /*!
 *  \brief          An interface to get HDMI Info and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetHDMIInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetAudioControl
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Audio Control Info and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetAudioControl(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : VWSS_JSPA_SetAudioControl
 *****************************************************************************/
 /*!
 *  \brief          An interface to set Audio Control Info
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_SetAudioControl(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : VWSS_JSPA_ProcessPowerMngrRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to set/get STB Operating Mode
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_ProcessPowerMngrRequest(VWSS_SP_REQUEST_PARAMS *request_params,
                        VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetVideoControl
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Video Control Info and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[OUT]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetVideoControl(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : VWSS_JSPA_SetVideoControl
 *****************************************************************************/
 /*!
 *  \brief          An interface to set Video Control Info
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_SetVideoControl(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp);

#endif /* VWSS_SP_JSPA_H_ */

