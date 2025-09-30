/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider
*  Task/Module Name    : SP
*  File Name           : vwss_sp_common.h
*  Author              : Anil Chatty
*  Originated          : 28-June-2016
*
*  Description         : This header provides common 'constants'/'structures'
*                       required by the SP module files.
*
******************************************************************************/

#ifndef VWSS_SP_COMMON_H_
#define VWSS_SP_COMMON_H_

#define JSON_STRING_ERROR                   "error"
#define JSON_STRING_CODE                    "code"
#define JSON_STRING_MESSAGE                 "message"
#define JSON_STRING_URI                     "uri"
#define JSON_STRING_INSTANCE                "instance"
#define JSON_STRING_PLAYERSTATE             "playerState"
#define JSON_STRING_VOLUMESTATE             "volumeState"
#define JSON_STRING_MUTE                    "mute"
#define JSON_STRING_LEVEL                   "level"
#define JSON_STRING_ITEM_TYPE               "itemType"
#define JSON_STRING_POSITION                "position"
#define JSON_STRING_AUDIO_TRACKS            "audioTracks"
#define JSON_STRING_PLAYBACK_STATE          "playbackState"
#define JSON_STRING_PLAYBACK_SPEED          "playbackSpeed"
#define JSON_STRING_MEDIA_FORMAT            "format"
#define JSON_STRING_TYPE_OF_ACTION          "typeOfAction"
#define JSON_STRING_FIELD_AUDIO_ID          "id"
#define JSON_STRING_FIELD_AUDIO_KIND        "kind"
#define JSON_STRING_FIELD_AUDIO_ENABLED     "enabled"
#define JSON_STRING_FIELD_TEXT_TRACK_ID     "id"
#define JSON_STRING_FIELD_TEXT_TRACK_MODE   "mode"
#define JSON_STRING_PARENTAL_RATING         "parentalRating"
#define JSON_STRING_PIN_ENTRY_REQUIRED      "pinEntryRequired"
#define JSON_STRING_CA_ERROR_CODE           "caErrorCode"

#define JSON_STRING_BUFFER_LEVEL_IN_BYTES       "buffer_level_in_bytes"
#define JSON_STRING_BUFFER_DURATION_IN_MILLI    "buffer_duration_in_milli"
#define JSON_STRING_OBSERVED_BITRATE            "observed_bitrate"
#define JSON_STRING_DOWNLOADED_CHUNK_NO         "downloaded_chunk_no"
#define JSON_STRING_DECODED_CHUNK_NO            "decoded_chunk_no"
#define JSON_STRING_DOWNLOADED_CHUNK_SIZE       "downloaded_chunk_size"
#define JSON_STRING_DECODED_CHUNK_SIZE          "decoded_chunk_size"
#define JSON_STRING_DOWNLOADED_CHUNK_BITRATE    "downloaded_chunk_bitrate"
#define JSON_STRING_DECODED_CHUNK_BITRATE       "decoded_chunk_bitrate"
#define JSON_STRING_SUB_CHANNEL_LIST_KBPS       "sub_channel_list_kbps"
#define JSON_STRING_ACTUAL_SUB_CHANNEL_NUMS     "actual_sub_channels_num"
#define JSON_STRING_ABR_ASSET_TYPE              "abrAssetType"
#define JSON_STRING_PLAYLIST_ELAPSED_TIME       "playlistElapsedTime"
#define JSON_STRING_PLAYLIST_PUBLISH_TIME       "playlistPublishTime"
#define JSON_STRING_VIDEO_SEGMENT_VALID         "videoSegmentValid"
#define JSON_STRING_VIDEO_SEGMENT_START         "videoSegmentStart"
#define JSON_STRING_VIDEO_SEGMENT_END           "videoSegmentEnd"
#define JSON_STRING_AUDIO_SEGMENT_VALID         "audioSegmentValid"
#define JSON_STRING_AUDIO_SEGMENT_START         "audioSegmentStart"
#define JSON_STRING_AUDIO_SEGMENT_END           "audioSegmentEnd"
#define JSON_STRING_SUBTITLE_SEGMENT_VALID      "subtitleSegmentValid"
#define JSON_STRING_SUBTITLE_SEGMENT_START      "subtitleSegmentStart"
#define JSON_STRING_SUBTITLE_SEGMENT_END        "subtitleSegmentEnd"
#define JSON_STRING_VIDEO_SEGMENT_DOWNLOAD_ELAPSED_TIME      "videoSegmentDownloadElapsedTime"
#define JSON_STRING_AUDIO_SEGMENT_DOWNLOAD_ELAPSED_TIME      "audioSegmentDownloadElapsedTime"
#define JSON_STRING_SUBTITLE_SEGMENT_DOWNLOAD_ELAPSED_TIME   "subtitleSegmentDownloadElapsedTime"


#define JSON_STRING_XPVR_AD_START_POSITION              "adStart"
#define JSON_STRING_XPVR_REPORTING_POSITION         "report"
#define JSON_STRING_XPVR_EVENT_TYPE  "event"
#define JSON_STRING_XPVR_HTTP_REQUEST_STATUS   "request"
#define JSON_STRING_XPVR_HTTP_RESPONSE_STATUS       "response"

#define JSON_STRING_AVCU_SAMPLE_BUFFER_SIZE              "avcuSampleBufferSize"
#define JSON_STRING_AVCU_LAST_POSITION_DELIVERED_BY_ABR  "avcuLastPositionDeliveredByABR"
#define JSON_STRING_AVCU_LAST_POSITION_DELIVERED_TO_MS   "avcuLastPositionDeliveredToMS"
#define JSON_STRING_AVCU_DRM_PROVISIONING_COMPLETE       "avcuDrmProvisionComplete"
#define JSON_STRING_AVCU_LICENSE_FETCH_TIME_AVG          "avcuLicenseFetchTimeAvg"
#define JSON_STRING_AVCU_LICENSE_FETCH_LAST_ERROR        "avcuLicenseFetchLastError"
#define JSON_STRING_AVCU_LICENSE_FETCH_NUM_FAILURES      "avcuLicenseFetchNumFailures"
#define JSON_STRING_AVCU_DECRYPTION_TIME_AVG             "avcuDecryptionTimeAverage"
#define JSON_STRING_AVCU_CONTENT_TYPE                    "avcuContentType"
#define JSON_STRING_AVCU_HLS_TYPE                        "avcuHlsType"
#define JSON_STRING_AVCU_DRM_TYPE                        "avcuDrmType"
#define JSON_STRING_AVCU_XCONN_NUMBER                    "avcuXconnection"
#define JSON_STRING_AVCU_MAXIMUM_VIDEO_SEGMENT_SIZE      "avcuMaxVideoSegSize"
#define JSON_STRING_AVCU_VIDEO_SEGMENT_START_TIME             "avcuVideoSegStartTime"
#define JSON_STRING_AVCU_AUDIO_SEGMENT_START_TIME             "avcuAudioSegStartTime"
#define JSON_STRING_AVCU_SUBTITLE_SEGMENT_START_TIME          "avcuSubtSegStartTime"
#define JSON_STRING_AVCU_VIDEO_SEGMENT_PRESENTATION_TIME      "avcuVideoSegPresentationTime"
#define JSON_STRING_AVCU_AUDIO_SEGMENT_PRESENTATION_TIME      "avcuAudioSegPresentationTime"
#define JSON_STRING_AVCU_SUBTITLE_SEGMENT_PRESENTATION_TIME   "avcuSubtSegPresentationTime"
#define JSON_STRING_AVCU_VIDEO_SEGMENT_INDEX                  "avcuVideoSegIndex"
#define JSON_STRING_AVCU_AUDIO_SEGMENT_INDEX                  "avcuAudioSegIndex"
#define JSON_STRING_AVCU_SUBTITLE_SEGMENT_INDEX               "avcuSubtSegIndex"
#define JSON_STRING_AVCU_VIDEO_SEGMENT_FIRST_POSITION         "avcuVideoSegFirstPos"
#define JSON_STRING_AVCU_AUDIO_SEGMENT_FIRST_POSITION         "avcuAudioSegFirstPos"
#define JSON_STRING_AVCU_SUBTITLE_SEGMENT_FIRST_POSITION      "avcuSubtSegFirstPos"

#define JSON_STRING_AVCU_ADAPTATION_SET_CHANGE_INFO      "avcuAdaptationSetChangeInfo"

#define JSON_STRING_AVCU_CURRENT_PERIOD_ID               "avcuCurrentPeriodId"
#define JSON_STRING_AVCU_NEW_PERIOD_ID                   "avcuNewPeriodId"

#define JSON_STRING_AVCU_STREAM_TYPE                     "streamType"
#define JSON_STRING_AVCU_STREAM_ID                       "streamId"
#define JSON_STRING_AVCU_STREAM_CODEC                    "codec"
#define JSON_STRING_AVCU_STREAM_LANGUAGE                 "language"

#define JSON_STRING_MS_VIDEO_BUFFER_SIZE                            "msVideoBufferSize"
#define JSON_STRING_MS_VIDEO_BUFFER_USED                            "msVideoBufferUsed"
#define JSON_STRING_MS_AUDIO_BUFFER_SIZE                            "msAudioBufferSize"
#define JSON_STRING_MS_AUDIO_BUFFER_USED                            "msAudioBufferUsed"
#define JSON_STRING_MS_SUBTITLE_BUFFER_SIZE                         "msSubtitleBufferSize"
#define JSON_STRING_MS_SUBTITLE_BUFFER_USED                         "msSubtitleBufferUsed"
#define JSON_STRING_MS_DECODER_VIDEO_BUFFER_SIZE                    "msDecoderVideoBufferSize"
#define JSON_STRING_MS_DECODER_VIDEO_BUFFER_USED                    "msDecoderVideoBufferUsed"
#define JSON_STRING_MS_DECODER_AUDIO_BUFFER_SIZE                    "msDecoderAudioBufferSize"
#define JSON_STRING_MS_DECODER_AUDIO_BUFFER_USED                    "msDecoderAudioBufferUsed"
#define JSON_STRING_MS_DECODER_SUBTITLE_BUFFER_SIZE                 "msDecoderSubtitleBufferSize"
#define JSON_STRING_MS_DECODER_SUBTITLE_BUFFER_USED                 "msDecoderSubtitleBufferUsed"
#define JSON_STRING_MS_LAST_WRITTEN_VIDEO_POSITION_TO_DECODER       "msLastWrittenVideoPositionToDecoder"
#define JSON_STRING_MS_LAST_DISPLAYED_VIDEO_POSITION_BY_DECODER     "msLastDisplayedVideoPositionByDecoder"
#define JSON_STRING_MS_LAST_WRITTEN_AUDIO_POSITION_TO_DECODER       "msLastWrittenAudioPositionToDecoder"
#define JSON_STRING_MS_VIDEO_BUFFER_PUMP_CURRENT_STATE              "msVideoBufferPumpCurrentState"
#define JSON_STRING_MS_VIDEO_BUFFER_BUFFERING_CURRENT_STATE         "msVideoBufferBufferingCurrentState"
#define JSON_STRING_MS_AUDIO_BUFFER_PUMP_CURRENT_STATE              "msAudioBufferPumpCurrentState"
#define JSON_STRING_MS_AUDIO_BUFFER_BUFFERING_CURRENT_STATE         "msAudioBufferBufferingCurrentState"
#define JSON_STRING_MS_SUBTITLE_BUFFER_PUMP_CURRENT_STATE           "msSubtitleBufferPumpCurrentState"
#define JSON_STRING_MS_SUBTITLE_BUFFER_BUFFERING_CURRENT_STATE      "msSubtitleBufferBufferingCurrentState"

#define JSON_STRING_TNL_TOTAL_NUM_OF_IFRAME                   "totalNumOfIframes"
#define JSON_STRING_TNL_IFRAME_SEGMENT_INFO_PER_PERIOD        "periodIframeInfo"
#define JSON_STRING_DURATION_FOR_EACH_PERIOD                  "periodDuration"
#define JSON_STRING_IFRAME_SEGMENT_COUNT_FOR_EACH_PERIOD      "numOfIframePerPeriod"
#define JSON_STRING_TNL_ACTUAL_WINDOW_START_INDEX             "actualWindowStart"
#define JSON_STRING_TNL_ACTUAL_WINDOW_END_INDEX               "actualWindowEnd"
#define JSON_STRING_TNL_DESIRED_WINDOW_START_INDEX            "desiredWindowStart"
#define JSON_STRING_TNL_DESIRED_WINDOW_END_INDEX              "desiredWindowEnd"
#define JSON_STRING_TNL_DECODE_WINDOW_START_INDEX             "decodeWindowStart"
#define JSON_STRING_TNL_DECODE_WINDOW_END_INDEX               "decodeWindowEnd"
#define JSON_STRING_TNL_LAST_DECODE_REQUEST_START_INDEX       "lastDecodeRequestStartIndex"
#define JSON_STRING_TNL_LAST_DECODE_REQUEST_SEGMENT_COUNT     "lastDecodeRequestSegmentCount"

#define JSON_STRING_EOF                     "endOfFileReached"
#define JSON_STRING_BOF                     "beginOfFileReached"
#define JSON_STRING_INPUT_REQUIRED          "inputRequired"
#define JSON_STRING_MSG_TYPE                "type"
#define JSON_STRING_OPTIONS                 "options"
#define JSON_STRING_ACTION                  "action"

#define JSON_RESULT_FIELD_EVENT_CONTENTID                   "id"
#define JSON_RESULT_FIELD_EVENT_EVENTID                     "eventId"
#define JSON_RESULT_FIELD_EVENT_TYPE                        "type"
#define JSON_RESULT_FIELD_EVENT_BROADCAST_DATE_TIME         "broadcastDateTime"
#define JSON_RESULT_FIELD_EVENT_DURATION                    "duration"
#define JSON_RESULT_FIELD_EVENT_SOURCE                      "source"
#define JSON_RESULT_FIELD_EVENT_PARENTALRATING              "parentalRating"
#define JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME       "scheme"
#define JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME_VALUE "dvb"
#define JSON_RESULT_FIELD_EVENT_PARENTALRATING_RATING       "rating"
#define JSON_RESULT_FIELD_EVENT_TITLE                       "title"
#define JSON_RESULT_FIELD_EVENT_GENRE                       "genres"
#define JSON_RESULT_FIELD_NDSDRMATTRIBUTES                  "ndsDrmAttributes"
#define JSON_RESULT_FIELD_ATTR_IPPV                         "isIppv"
#define JSON_RESULT_FIELD_ATTR_OPPV                         "isOppv"
#define JSON_RESULT_FIELD_ATTR_SUBSCRIPTION                 "isSubscription"
#define JSON_RESULT_FIELD_ATTR_DRMFREE                      "isDrmFree"
#define JSON_RESULT_FIELD_EVENT_SYNOPSIS                    "synopsis"
#define JSON_RESULT_FIELD_EVENT_BROADCASTER                 "broadcaster"

#define JSON_RESULT_FIELD_EVENT_CREATED                     "created"
#define JSON_RESULT_FIELD_EVENT_LASTMODIFIED                "lastModified"
#define JSON_RESULT_FIELD_EVENT_STATE                       "state"
#define JSON_RESULT_FIELD_EVENT_CONTENT_DETAILS             "content"
#define JSON_RESULT_FIELD_EVENT_START_TIME                  "startTime"
#define JSON_RESULT_FIELD_EVENT_CHANNELID                   "channelId"
#define JSON_RESULT_FIELD_EVENT_SCHEDULEINSTANCE            "scheduleInstance"
#define JSON_RESULT_FIELD_EVENT_BOOKING_START_TIME          "bookingStartTime"
#define JSON_RESULT_FIELD_EVENT_BOOKING_DURATION            "bookingDuration"
#define JSON_RESULT_FIELD_EVENT_SERIESID                    "seriesId"
#define JSON_RESULT_FIELD_EVENT_RECURRENCE                  "recurrence"
#define JSON_RESULT_FIELD_EVENT_KEEP                        "keep"
#define JSON_RESULT_FIELD_EVENT_BOOKING_TYPE                "bookingType"
#define JSON_RESULT_FIELD_EVENT_SIZE_ON_DISK                "sizeOnDisk"
#define JSON_RESULT_FIELD_EVENT_PLAYABLE                    "playable"
#define JSON_RESULT_FIELD_EVENT_VIEWED                      "viewed"
#define JSON_RESULT_FIELD_EVENT_VIEWED_POSITION             "lastPosition"
#define JSON_STRING_EVENTTYPE                               "eventType"
#define JSON_STRING_EVENTTYPE_PLAYERSTATECHANGED            "PlayerStateChanged"
#define JSON_STRING_EVENTTYPE_CONTENTCHANGE                 "ContentPlayOutChanged"
#define JSON_STRING_DIALOGUE_DISPLAYED                      "DialogueDisplayed"
#define JSON_RESULT_FIELD_AUDIO_ID                          "id"
#define JSON_RESULT_FIELD_AUDIO_KIND                        "kind"
#define JSON_RESULT_FIELD_AUDIO_LABEL                       "label"
#define JSON_RESULT_FIELD_AUDIO_LANGUAGE                    "language"
#define JSON_RESULT_FIELD_AUDIO_ENABLED                     "enabled"
#define JSON_RESULT_FIELD_AUDIO_TYPE                        "audioType"
#define JSON_RESULT_FIELD_SYSTEM_STATE                      "systemState"
#define JSON_STRING_SELECTED_HORIZONTAL_RESOLUTION          "horizontalRes"
#define JSON_STRING_SELECTED_VERTICAL_RESOLUTION            "verticalRes"

#define JSON_FIELD_ID                                       "id"

#define VWS_MAX_AUDIO_CONTENT_LENGTH                 32
#define VWS_MAX_AUDIO_ID_LENGTH                            16
#define VWS_MAX_SYNOPSIS_LENGHT             255
#define VWSS_GENRE_BUFFER_LENGTH            16

#define KEY_DOWN_BIT_SET   0x00010000
#define VWSS_MAX_FIFO_LENGTH    30
#define VWSS_KEY_MSG_TYPE 4


#define VWSS_MAX_PLAYERSTATE_ITEM_LENGHT 25
#define VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT 255
#define VWSS_MAX_URI_LENGHT 100
#define VWSS_HEX_BYTE_STRING_LEN 2
#define VWSS_MAX_VERSION_STRING_LEN 128

#define VWSS_TOTAL_ERROR_NUM     15             /*Total number of error*/
#define VWSS_CA_TOTAL_ERROR_NUM  12             /*Total number of CA error*/

#define VWSS_SIGNAL_LOSS_ERROR_INDEX  VWSS_CA_TOTAL_ERROR_NUM
#define VWSS_SIGNAL_ERROR_INDEX (VWSS_CA_TOTAL_ERROR_NUM + 1)
#define VWSS_NO_PLAYOUT_ERROR_INDEX (VWSS_CA_TOTAL_ERROR_NUM + 2)

#define VWSS_SPEED_STRING_LENGTH           7
#define VWSS_LSB_PARAM                     0
#define VWSS_HSB_PARAM                     1
#define VWSS_SPEED_SEARCH_PATTERN          ":%s:"
#define VWSS_SPEED_DECIMAL_VALUE_1X        1000L

#define VWS_TEMP_STRING_LENGTH_8B            8
#define VWS_TEMP_STRING_LENGTH_16B           16
#define VWS_TEMP_STRING_LENGTH_32B           32
#define VWS_TEMP_STRING_LENGTH_64B           64
#define VWS_TEMP_STRING_LENGTH_128B          128
#define VWS_TEMP_STRING_LENGTH_256B          256
#define VWS_TEMP_STRING_LENGTH_2048B        2048
#define REF_BOOL_VALUE_TRUE                 "true"
#define REF_BOOL_VALUE_FALSE                "false"

#define COMMA                               ","
#define NEW_LINE                            '\n'

/*Table of Error msg which will contain error in blocks like CA error in one block and other error in other blcok*/

#define VWSS_ERROR_TABLE                                                                                        \
{                                                                                                                       \
    { APP_CA_MSG_INSERT_CARD,                              (UBYTE *)"Please insert your smartcard"  },\
    { APP_CA_MSG_CARD_INVALID,                             (UBYTE *)"The smartcard inserted in STB is invalid"},\
    { APP_CA_MSG_SERVICE_BLOCKED,                          (UBYTE *)"This service is blocked"               },\
    { APP_CA_MSG_INVALID_VIEWING_CA_PACKET,                (UBYTE *)"Invalid CA Packet"       },\
    { APP_CA_MSG_CARD_NOT_AUTHORISED,                      (UBYTE *)"The smartcard is not authorized"               },\
    { APP_CA_MSG_VIEWING_NOT_ALLOWED,                      (UBYTE *)"Viewing not allowed"               },\
    { APP_CA_MSG_WRONG_VIEWING_CARD,                       (UBYTE *)"Incorrect smartcard inserted in STB"               },\
    { APP_CA_MSG_PARENTAL_RATING_EXCEEDED,                 (UBYTE *)"Parental rating exceeded"              },\
    { APP_CA_MSG_SPENDING_LIMIT_EXCEEDED,                  (UBYTE *)"Spending limit exceeded"               },\
    { APP_CA_MSG_CHANNEL_BLOCKED,                          (UBYTE *)"This service is blocked"               },\
    { APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED,              (UBYTE *)"Spending limit exceeded"               },\
    { APP_CA_MSG_SERVICE_BLACKED_OUT,                      (UBYTE *)"This service is blacked out"               },\
    { VWSS_SIGNAL_LOSS_ERROR_INDEX,                        (UBYTE *)"Unable to receive signal.This could be due to bad weather"},\
    { VWSS_SIGNAL_ERROR_INDEX,                             (UBYTE *)"Signal is undefined, STB is either connected or not with signal"},\
    { VWSS_NO_PLAYOUT_ERROR_INDEX,                         (UBYTE *)"Signal is connected but no playback started"}\
}

#ifndef NELEMENTS
#define NELEMENTS(array)                ((sizeof(array)/sizeof(array[0])))
#endif

typedef struct _UI_DIALOG_ACTION_PAYLOAD_
{
    char * msg_title;  /*UI dialog title*/
    int *  action;      /*actions like STOP, REWIND ...*/
    char * action_string;
    int    dialog_type;  /*input required as Action,Pinentry,text entry*/
    USHORT msg_title_len;
    USHORT action_string_len; /*action lable max string length of one item*/
    USHORT action_string_total_len; /*total length of all actions lable string inside the char array*/
    USHORT no_of_actions; /*Total number for actions shown in UI dialog*/
    BOOLEAN is_dialog_shown; /*UI dialog shown/ not shown to user*/
} UI_DIALOG_ACTION_PAYLOAD;

#endif /* !SP_H_ */

