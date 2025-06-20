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
*  Task/Module Name    :  RemoteAction                                        *
*  File Name           :  remoteaction.h                                      *
*  Author              :  Ashwin Nagaraja                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module which deals with remote diagnostics of STB   *
*                                                                             *
*                                                                             *
*******************************************************************************/
#ifndef _REMOTEACTION_H
#define _REMOTEACTION_H

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#define REMOTE_ACTION_STRING_DATA_MAX_LENGTH    (10)
#define REMOTE_ACTION_PIN_MAX_LENGTH            (4)

/* Maximum length of the retry queue */
#define REMOTE_BOOK_RETRY_QUEUE_LENGTH  (10)

/* External URI playback related properties */
#define REMOTE_ACTION_EXTERNAL_PLAY_URL_MAX_LEN             (1024)
#define REMOTE_ACTION_EXTERNAL_PLAY_TITLE_MAX_LEN           (256)
#define REMOTE_ACTION_EXTERNAL_PLAY_PROTOCOL_INFO_MAX_LEN   (256)
#define REMOTE_ACTION_EXTERNAL_PLAY_ITEM_CLASS_MAX_LEN      (256)

#define REMOTE_ACTION_UIDIALOG_ACTIONS_MAX (10)
#define REMOTE_ACTION_UIDIALOG_STRING_MAX_LEN (512)
#define REMOTE_ACTION_AVT_MAX_UDN_SIZE   (41)

/*************************************Common Macros******************************/


/***********Enums**************************************************************/

typedef enum _REMOTE_ACTION_SOURCE
{
    REMOTE_ACTION_SOURCE_NONE = 0,
    REMOTE_ACTION_SOURCE_PANORAMA = 0x01,
    REMOTE_ACTION_SOURCE_COMPANION_DEVICE = 0x02,
    REMOTE_ACTION_SOURCE_EMMG = 0x04
} REMOTE_ACTION_SOURCE;

typedef enum _REMOTE_ACTION_STATUS
{
    REMOTE_ACTION_STATUS_SUCCESS = 1,
    REMOTE_ACTION_STATUS_ACCEPTED,
    REMOTE_ACTION_STATUS_FAILURE
} REMOTE_ACTION_STATUS;

typedef enum _REMOTE_UI_DIALOG_POPUP_ACTION
{
    REMOTE_UI_DIALOG_POPUP_ACTION_NONE,
    REMOTE_UI_DIALOG_POPUP_ACTION_REWIND = 1,
    REMOTE_UI_DIALOG_POPUP_ACTION_STOP,
    REMOTE_UI_DIALOG_POPUP_ACTION_FORWARD,
    REMOTE_UI_DIALOG_POPUP_ACTION_JUMPTOLIVE,
    REMOTE_UI_DIALOG_POPUP_ACTION_PLAY,
    REMOTE_UI_DIALOG_POPUP_ACTION_STANDBY,
    REMOTE_UI_DIALOG_POPUP_ACTION_CANCEL,
    REMOTE_UI_DIALOG_POPUP_ACTION_NEXT,
    REMOTE_UI_DIALOG_POPUP_ACTION_PREVIOUS
} REMOTE_UI_DIALOG_POPUP_ACTION;

typedef enum _REMOTE_UI_DIALOG_POPUP_ACTION_TYPE
{
    REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_NONE,
    REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_ACTION = 1,
    REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_NUMBER_ENTRY,
    REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_EMAIL_ENTRY,
    REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_TEXT_ENTRY
} REMOTE_UI_DIALOG_POPUP_ACTION_TYPE;

typedef enum _REMOTE_ACTION_FAILURE_REASONS
{
    FAILURE_NONE = 0,
    UNKNOWN_ERROR = 1,
    CONTENT_NOT_FOUND = 2,
    TRANSPORT_LOCKED = 3,
    ACTION_NOT_ALLOWED = 4,
    MAX_SESSION_EXCEEDED = 5,
    OIG_CONNECTION_FAILED = 6,
    INVALID_LOCATOR = 7,
    FAILED_IN_DATA_RETRIEVAL = 8,
    CA_PROBLEM = 9,
    AUTHORIZATION_PROBLEM = 10,
    BOOKING_FAILED = 11,
    SESSION_ERROR = 12,
    ALREADY_BOOKED = 13,
    EPG_BUSY = 14,
    PURCHASE_PROBLEM = 15,
    FECM_VALIDATION_ERROR = 16,
    PURCHASE_IN_PROGRESS = 17,
    FTA_SCAN_IN_PROGRESS = 18,
    SESSION_EXPIRED = 19,
    PURCHASE_REQUIRED = 20,
    TEMP_BOOKING_FOR_PURCHASE = 21,
    CARD_NOT_AVAILABLE = 22,
    INVALID_SUBSCRIPTION = 23,
    NETWORK_ERROR = 24,
    DOWNLOAD_FAILED = 25,
    NO_PDL_SUBSCRIPTION = 26,
    INVALID_INPUT_VALUE = 27,
    CONFLICT_EXISTS = 28,
    NO_DISK_CONNECTED = 29,
    DISK_FULL = 30,
    DISK_ERROR = 31,
    ITEM_CURRENTLY_PLAYING = 32,
    PURCHASE_FAILED_INSUFFICIENT_CREDIT = 33,
    PURCHASE_FAILED_CARD_ERROR = 34,
    CANNOT_PROCESS_OFFER_CARD_ERROR = 35,
    PURCHASE_FAILED_PPV_SLOTS_FULL = 36,
    ACTIVE_RECORD_TASK = 37,
    INVALID_SEEK_TARGET = 38,
    IPPV_PURCHASE_NOT_ALLOWED = 39,
    UIDIALOG_NOT_SHOWN = 40,
    METADATA_QUERY_FAILURE = 41,
    SERVER_NOT_AVAILABLE = 42,
    REQUIRED_PROPERTY = 43
} REMOTE_ACTION_FAILURE_REASONS;

typedef enum _APPLICATION_STATUS_UPDATE
{
    APPLICATION_STATUS_UPDATE_NONE = 0,
    APPLICATION_STATUS_UPDATE_USER_PIN_REQUIRED_SERVICE_BLOCKED = 1,
    APPLICATION_STATUS_UPDATE_USER_PIN_REQUIRED_EXCEEDED_EVENT_RATING = 2,
    APPLICATION_STATUS_UPDATE_USER_PIN_REQUIRED_EVENT_IS_LOCKED = 3,
    APPLICATION_STATUS_UPDATE_USER_PIN_INCORRECT = 4,
    APPLICATION_STATUS_UPDATE_USER_PIN_BLOCKED = 5,
    APPLICATION_STATUS_UPDATE_USER_PIN_CORRECT = 6,
    APPLICATION_STATUS_UPDATE_USER_PIN_CLEARED = 7
} APPLICATION_STATUS_UPDATE;

typedef enum _REMOTE_ACTION_TYPE
{
    REMOTE_ACTION_NONE = 0,
    REMOTE_ACTION_REBOOT = 1,
    REMOTE_ACTION_FACTORY_RESET = 2,
    REMOTE_ACTION_FORMAT_HARDDISK = 3,
    REMOTE_ACTION_SET_AUDIO_DELAY = 101,
    REMOTE_ACTION_SET_AUDIO_STATUS = 102,
    REMOTE_ACTION_SET_PRIMARY_AUDIO_LANGUAGE = 103,
    REMOTE_ACTION_SET_SECONDARY_AUDIO_LANGUAGE = 104,
    REMOTE_ACTION_SET_SCART_TV_VIDEO_OUTPUT_FORMAT =105,
    REMOTE_ACTION_SET_RECORD_START_GUARD_TIME =106,
    REMOTE_ACTION_SET_RECORD_END_GUARD_TIME = 107,
    REMOTE_ACTION_SET_DISK_MANAGEMENT_MODE = 108,
    REMOTE_ACTION_SET_REVIEW_BUFFER_DEPTH = 109,
    REMOTE_ACTION_SET_PRIMARY_SUBTITLE_LANGUAGE = 110,
    REMOTE_ACTION_SET_SECONDARY_SUBTITLE_LANGUAGE = 111,
    REMOTE_ACTION_SET_SUBTITLE_STATUS = 112,
    REMOTE_ACTION_SET_SD_VIDEO_ASPECT_RATIO = 113,
    REMOTE_ACTION_SET_HD_VIDEO_ASPECT_RATIO = 114,
    REMOTE_ACTION_SET_SD_VIDEO_CONVERSION_SETTING = 115,
    REMOTE_ACTION_SET_HD_VIDEO_CONVERSION_SETTING = 116,
    REMOTE_ACTION_SET_STANDBY_STATUS = 117,
    REMOTE_ACTION_SET_HDMI_OUTPUT_STATUS = 118,
    REMOTE_ACTION_SET_HDMI_VIDEO_OUTPUT_RESOLUTION = 119,
    REMOTE_ACTION_SET_SCART_VCR_VIDEO_OUTPUT_FORMAT = 120,
    REMOTE_ACTION_SET_URGENT_MESSAGES_ICON_ENABLE_STATUS = 121,
    REMOTE_ACTION_SET_REMINDER_NOTIFICATION_TIME = 122,
    REMOTE_ACTION_SET_REMINDER_AUTO_TUNE_STATUS = 123,
    REMOTE_ACTION_SET_CHANNEL_BANNER_TIMEOUT = 124,
    REMOTE_ACTION_SET_EPG_LANGUAGE = 125,
    REMOTE_ACTION_SET_PARENTAL_LEVEL = 126,
    REMOTE_ACTION_SET_AUTO_STANDBY_STATUS = 127,
    REMOTE_ACTION_SET_HDMI_DIGITAL_AUDIO_FORMAT = 128,
    REMOTE_ACTION_SET_AUDIO_VOLUME = 129,
    REMOTE_ACTION_SET_SPDIF_AUDIO_FORMAT = 130,
    REMOTE_ACTION_SET_SPDIF_AUDIO_OUTPUT = 131,
    REMOTE_ACTION_SET_HDMI_AUDIO_DELAY = 132,
    REMOTE_ACTION_SET_RCU_PROTOCOL = 133,
    REMOTE_ACTION_SET_PDL_PLAYSTART_MODE = 134,
    REMOTE_ACTION_STREAMPLAYER_PLAY_START = 201,
    REMOTE_ACTION_STREAMPLAYER_PLAY_STOP =  202,
    REMOTE_ACTION_STREAMPLAYER_SET_SPEED = 203,
    REMOTE_ACTION_STREAMPLAYER_SET_POSITION = 204,
    REMOTE_ACTION_PDL_EVENT_BOOKING = 301, /*This deprectaed define has to be removed once it's being removed from java*/
    REMOTE_ACTION_PDL_EVENT_BOOKING_EX = 302,
    REMOTE_ACTION_PDL_EVENT_REMOVE_BOOKING = 303,
    REMOTE_ACTION_PDL_EVENT_CONFIRM_BOOKING = 304,
    REMOTE_ACTION_SET_PLAYBACK_PIN = 305,
    REMOTE_ACTION_GET_OFFER_DETAILS = 306,
    REMOTE_ACTION_GET_DEVICE_INFORMATION = 307,
    REMOTE_ACTION_GET_UI_DIALOG = 401,
    REMOTE_ACTION_LAUNCH_NETFLIX_APPLICATION = 501,
    REMOTE_ACTION_EXIT_NETFLIX_APPLICATION = 502
} REMOTE_ACTION_TYPE;

typedef enum _REMOTE_ACTION_DEVICE_INFO_TYPE
{
    REMOTE_ACTION_DEVICE_INFO_TYPE_NONE,
    REMOTE_ACTION_DEVICE_INFO_TYPE_CATALOG_ID
} REMOTE_ACTION_DEVICE_INFO_TYPE;

/***********Structures**************************************************************/
/* External HTTP URI Playback params to carry title, URL, protocol info and the type of the UPnP Object */
typedef struct _REMOTEACTION_EXTERNAL_PLAY_PARAMS
{
  UBYTE content_title[REMOTE_ACTION_EXTERNAL_PLAY_TITLE_MAX_LEN];
  UBYTE content_url[REMOTE_ACTION_EXTERNAL_PLAY_URL_MAX_LEN];
  UBYTE protocol_info[REMOTE_ACTION_EXTERNAL_PLAY_PROTOCOL_INFO_MAX_LEN];
  UBYTE item_class[REMOTE_ACTION_EXTERNAL_PLAY_ITEM_CLASS_MAX_LEN];
}REMOTEACTION_EXTERNAL_PLAY_PARAMS;

typedef struct _REMOTEACTION_STREAMPLAY_PARAMS
{
    LOCATOR locator;
    PLAY_CONFIG_PARAM playback_config;
    STREAM_TYPE stream_type;
    UBYTE delivery_type;
    UBYTE delivery_sub_type;
    /* External HTTP URI Playback params */
    REMOTEACTION_EXTERNAL_PLAY_PARAMS external_play_params;
}REMOTEACTION_STREAMPLAY_PARAMS;

typedef struct _REMOTEACTION_PDL_PARAMS
{
    LOCATOR locator;
    ULONG offer_id;
    UBYTE pin[REMOTE_ACTION_PIN_MAX_LENGTH + 1];
    union
    {
        UBYTE *fecm; /*This is valid only if remote action is REMOTE_ACTION_PDL_EVENT_CONFIRM_BOOKING*/
        ULONG purchase_required; /*This is valid only if remote action is REMOTE_ACTION_PDL_EVENT_BOOKING_EX*/
    } pdl_data;
}REMOTEACTION_PDL_PARAMS;

typedef struct _REMOTEACTION_DEVICE_INFORMATION_PARAMS
{
    REMOTE_ACTION_DEVICE_INFO_TYPE dev_info_type;
    ULONG dev_info_value;
}REMOTEACTION_DEVICE_INFORMATION_PARAMS;

typedef struct _REMOTE_ACTION_PAYLOAD
{
    REMOTE_ACTION_SOURCE source;
    REMOTE_ACTION_TYPE action_type;
    ULONG handle;
    union
    {
        BOOLEAN enable;
        ULONG value;
        VIDEO_MODE video_mode;
        UBYTE string[REMOTE_ACTION_STRING_DATA_MAX_LENGTH];
        UBYTE pin[REMOTE_ACTION_PIN_MAX_LENGTH + 1];
        REMOTEACTION_PDL_PARAMS remote_pdl_params;
        REMOTEACTION_STREAMPLAY_PARAMS remote_play_params;
        REMOTEACTION_DEVICE_INFORMATION_PARAMS device_info_params;
        UBYTE *dial_payload;
    } data;
} REMOTE_ACTION_PAYLOAD;

typedef struct _REMOTE_ACTION_RETRY_ITEM
{
    UBYTE                   no_of_retry_done;
    USHORT                  expiry_date;
    REMOTE_ACTION_PAYLOAD   payload;
}REMOTE_ACTION_RETRY_ITEM;

typedef struct _REMOTE_ACTION_RETRY_QUEUE
{
    UBYTE                       no_of_entries;
    UBYTE                       current_index;
    REMOTE_ACTION_RETRY_ITEM   retry_entry[REMOTE_BOOK_RETRY_QUEUE_LENGTH];
}REMOTE_ACTION_RETRY_QUEUE;

typedef struct _REMOTE_ACTION_RETRY
{
    BOOLEAN                     waiting_for_response;
    BOOLEAN                     is_timer_on;
    TIMEUTIL_TIMER              timer;
    REMOTE_ACTION_RETRY_QUEUE   queue;
}REMOTE_ACTION_RETRY;

typedef struct _REMOTE_ACTION_UIDIALOG_PARAMS
{
	UBYTE dialog_title[REMOTE_ACTION_UIDIALOG_STRING_MAX_LEN];
	REMOTE_UI_DIALOG_POPUP_ACTION_TYPE dialog_type;
	USHORT actions_num;
	ULONG action[REMOTE_ACTION_UIDIALOG_ACTIONS_MAX];
	UBYTE action_string[REMOTE_ACTION_UIDIALOG_ACTIONS_MAX][REMOTE_ACTION_UIDIALOG_STRING_MAX_LEN];
	BOOLEAN is_dialog_shown;
}REMOTE_ACTION_UIDIALOG_PARAMS;

typedef struct _REMOTE_ACTION_PURCHASE_OPTION_INFO
{
    UBYTE entitlement_type;
    UBYTE entitlement_status;
    UBYTE price_array[EPGE_MAX_PRICE_STRING_LENGTH];
    ULONG problem[(CA_MAX_NUM_PROBLEM_BYTES/sizeof(ULONG))];/* problem bytes to be set for various problems */
} REMOTE_ACTION_PURCHASE_OPTION_INFO;

typedef struct _REMOTE_ACTION_RESPONSE_EVENT
{
    REMOTE_ACTION_PAYLOAD request_event;
    LOCATOR locator;
    REMOTE_ACTION_STATUS status;
    REMOTE_ACTION_FAILURE_REASONS reason;
    union
    {
        REMOTE_ACTION_UIDIALOG_PARAMS uidialog_params;
        REMOTE_ACTION_PURCHASE_OPTION_INFO purchase_option;
        REMOTEACTION_DEVICE_INFORMATION_PARAMS device_info;
    }response_data;
}REMOTE_ACTION_RESPONSE_EVENT;


typedef void
    (*RemoteActionCallback)(_out_ REMOTE_ACTION_SOURCE source, _out_ REMOTE_ACTION_TYPE type);

/**************************************************************************************/
/* Function     :   ENGAPIRemoteActionRegisterRemoteActionHandler                     */
/* Description  :   Registration of handler function                                  */
/* Returns      :   void                                                              */
/* Parameters   : _in_ RemoteActionCallback handler, callback function                */
/**************************************************************************************/
void
    ENGAPIRemoteActionRegisterRemoteActionHandler(_in_ RemoteActionCallback handler);

/**************************************************************************************/
/* Function     :   ENGAPIREMOTEACTIONGetRemoteActionData                             */
/* Description  :   Get the remote action data                                        */
/* Returns      :   STATUS : OK if success, else ERROR                                */
/* Parameters   :  _out_ REMOTE_ACTION_PAYLOAD, the remote action payload             */
/**************************************************************************************/
STATUS ENGAPIREMOTEACTIONGetRemoteActionData(_out_ REMOTE_ACTION_PAYLOAD* data);

/**************************************************************************************/
/* Function     :   ENGAPIREMOTEACTIONSetRemoteActionStatus                           */
/* Description  :   Set the status of the remote action performed by application      */
/* Returns      :   STATUS : OK if success, else ERROR                                */
/* Parameters   : _in_ REMOTE_ACTION_RESPONSE_EVENT *remote_action_response_event*/
/**************************************************************************************/
STATUS ENGAPIREMOTEACTIONSetRemoteActionStatus(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *remote_action_response_event);

/**************************************************************************************/
/* Function     :   ENGAPIREMOTEACTIONSetApplicationStatus                            */
/* Description  :   Set the status of the  application                                */
/* Returns      :   STATUS : OK if success, else ERROR                                */
/* Parameters   :   _in_ ULONG reason,reason of failure/success of the application    */
/*                  status                                                            */
/*                                                                                    */
/**************************************************************************************/
STATUS ENGAPIREMOTEACTIONSetApplicationStatus(_in_ ULONG reason);

/**************************************************************************************/
/* Function     :   REMOTEACTION_NotifyRemoteAction                                   */
/* Description  :   Used by remote diag or companion deivce component of engine       */
/*                  to notify Application of remote action                            */
/* Returns      :   STATUS : OK if success, else ERROR                                */
/* Parameters   :   _in_ REMOTE_ACTION_PAYLOAD *payload, payload associated with      */
/*                      Remote action                                                 */
/**************************************************************************************/
STATUS REMOTEACTION_NotifyRemoteAction(_out_ REMOTE_ACTION_PAYLOAD *payload);

/**************************************************************************************/
/* Function     :   REMOTEACTION_SetPayload                                           */
/* Description  :   This method will cache the EMM in the retry queue.                */
/*                                                                                    */
/* Returns      :   void                                                              */
/* Parameters   :   _in_ REMOTE_ACTION_PAYLOAD *payload - EMM payload                  */
/*                  _in_ cmd_expiry_date - expiration date of the payload             */
/**************************************************************************************/
void REMOTEACTION_SetPayload(_in_ REMOTE_ACTION_PAYLOAD *retry_payload, _in_ USHORT cmd_expiry_date);

#ifdef FEATURE_REMOTE_BOOKING
/************************************************************************************/
/* Function     :   REMOTEACTION_SelfEventPostHandler                                              */
/* Description  :   Handler function for handling AP_EV_MISC_REMOTE_BOOK_NOTIFICATION  */
/* Returns      :   void                                                            */
/* Parameters   : _in_ ULONG event                                                  */
/*                _in_ void *payload : Payload related to remote book events       */
/************************************************************************************/
void REMOTEACTION_EventHandler(_in_ ULONG event, _in_ void *payload);
#endif

/***************************************************************************/
/* Function: REMOTEACTION_DecryptPin                                       */
/* Description: Function to decrypt pin which is encrypted by using        */
/*                               domain id(3rd,5th,7th and 11th digits)    */
/* Returns: returns OK if success, else ERROR on failure                   */
/* Parameters: _in_ UBYTE *encrypted_pin - encrypted pin                   */
/*             _out_ UBYTE *decrypted_pin - decrypted pin the max length   */
/*                            should be REMOTE_ACTION_PIN_MAX_LENGTH       */
/***************************************************************************/
STATUS REMOTEACTION_DecryptPIN(_in_ UBYTE *encrypted_pin, _out_ UBYTE *decrypted_pin);

#endif /* _REMOTEACTION_H */

