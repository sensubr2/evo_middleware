/******************************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
********************************************************************************
*
* Project Name     :
* Task/Module Name :
* File Name        : media_event_logger.c
* Author           : Ruchi
* Description      : Log media playback-related events.
*
*******************************************************************************/
#include <string.h>
#include <stdlib.h>         /* for atoi() */

#include "middleware_headers.h"
#include "apidlddg.h"
#include "diagnostics.h"
#include "svmcontext.h"
#define PTS VIDEO_PTS
#include <videodecoder.h>
#undef PTS
#include "stream.h"

#include "vwss_api_types.h"
#include "vwss_util.h"

#ifdef ENABLE_CLOUD_SYNC_SEK_UPDATE
#include "dp_db_service.h"
#include "sek_update.h"
#endif

/* LPS includes */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "storage.h"

#include "logger_dbus_init.h"
#include "event_logger.h"

#include "logger_debug.h"

/* Static function prototype */
static STATUS ExtractUrlParameter(const char* url, size_t urlLength, const char* paramName, char* output, size_t outputSize);
static BOOLEAN PreRollAdPresent(MEDIAPLAYER_AD_LIST *ad_list);
static STATUS GetAdList(MEDIAPLAYER_SESSION_HANDLE sessionHandle, MEDIAPLAYER_AD_LIST *ad_list);

// To store content instance id of assets played back over HTTP.
#define MEDIAPLAYER_MAX_CONTENT_INSTANCE_ID_LENGTH 512

// Content types are LIVE/RECORDING/VOD/RESTART/CATCHUP/CDVR/REVIEW_BUFFER.
#define CONTENT_TYPE_LENGTH 16

// To store content instance id (of assets played back over HTTP) + "#contentId"
#define CONTENT_INSTANCE_ID_INFO_MSG_LENGTH MEDIAPLAYER_MAX_CONTENT_INSTANCE_ID_LENGTH + CONTENT_ID_FIELD_LENGTH

// To store the mediaplayer error reason
#define MEDIAPLAYER_ERROR_REASON_INFO_MSG_LENGTH 52

// To store the mediaplayer error MEDIAPLAYER_ERROR_REASON_INFO_MSG_LENGTH + network reason + error code + isFatal + isDRMError + "#error"
#define MEDIAPLAYER_ERROR_STRING_INFO_MSG_LENGTH (MEDIAPLAYER_ERROR_REASON_INFO_MSG_LENGTH + 68)

// To convert bitrate from bps to kbps.
#define KILOBYTE_CONVERSION_FACTOR 1024

// Typical length for "yyyy-MM-dd'T'hh:mm:ss.fffZ" date format.
#define UTC_DATE_FORMAT_LENGTH 25

// Maximum length for URL parameter names (e.g., "adId=", "adType=")
#define MAX_URL_PARAM_NAME_LENGTH 64

// Maximum length for ad ID buffer
#define MAX_AD_ID_LENGTH 256

// Maximum length for ad position buffer (e.g., "pre-roll", "mid-roll", "post-roll")
#define MAX_AD_POSITION_LENGTH 64

// Maximum length for ad asset name buffer
#define MAX_AD_ASSET_NAME_LENGTH 256

// Maximum length for ad duration string buffer
#define MAX_AD_DURATION_STRING_LENGTH 64

/* MAX_RECORD_TIME_INFO_MSG_LENGTH must hold start time, end time, duration
 * along with the relevant fields.
 * MAX_RECORD_TIME_INFO_MSG_LENGTH =
 *    17 (#recordStartTime=) + 24 (start time in UTC)
 *  + 15 (#recordEndTime=)   + 24 (end time in UTC)
 *  + 16 (#recordDuration=)  + remaining characters (duration length)
 * Duration field supports up to 10^10 seconds with this length.
 */
#define MAX_RECORD_TIME_INFO_MSG_LENGTH 60 + 2*UTC_DATE_FORMAT_LENGTH

#define MAX_NO_OF_PLAYER_SESSION 2

#define AUDIO_AAC         "aac"
#define AUDIO_HE_AAC      "he-aac"
#define AUDIO_DOLBY       "dolby"
#define AUDIO_DOLBY_PLUS  "dolby-plus"
#define AUDIO_MPEG        "mpeg"

/* Ad position string constants and their lengths (excluding null terminator) */
#define AD_POSITION_PRE_ROLL        "Pre-roll"
#define AD_POSITION_MID_ROLL        "Mid-roll"
#define AD_POSITION_POST_ROLL       "Post-roll"
#define AD_POSITION_PRE_ROLL_LEN    (sizeof(AD_POSITION_PRE_ROLL) - 1)
#define AD_POSITION_MID_ROLL_LEN    (sizeof(AD_POSITION_MID_ROLL) - 1)
#define AD_POSITION_POST_ROLL_LEN   (sizeof(AD_POSITION_POST_ROLL) - 1)

/* Milliseconds to seconds conversion */
#define MILLISECONDS_PER_SECOND 1000U

static UBYTE f_vodContentId[MEDIAPLAYER_MAX_URL_LENGTH] = {0};

static UBYTE f_vodStopContentInstanceIdMsg[CONTENT_INSTANCE_ID_INFO_MSG_LENGTH] = {0};

static MEDIAPLAYER_SESSION_HANDLE f_sessionHandle = INVALID_PLAYER_SESSION_HANDLE;

static MEDIAPLAYER_CLIENT_HANDLE f_client_handle = INVALID_PLAYER_CLIENT_HANDLE;

static ALTERNATE_LANG_CODES f_alternate_lang_codes = {NULL, NULL, 0, 0};

typedef struct _SESSION_INFO
{
    UBYTE contentType[CONTENT_TYPE_LENGTH];
    UBYTE contentInstanceId[MEDIAPLAYER_MAX_CONTENT_INSTANCE_ID_LENGTH]; // instanceId of VOD assets.
    UBYTE url[MEDIAPLAYER_MAX_URL_LENGTH]; // playback url.
    UBYTE sessionId[LOGGER_SESSION_ID_LENGTH];
    UBYTE channelName[MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH]; // ABR Linear Channel Name.
    UBYTE eventName[MEDIAPLAYER_MAX_EVENT_NAME_LENGTH];  // ABR Linear Event Name.
} SESSION_INFO;

// When VOD playback succeeds LIVE playback, NotifyStopSession() is seen to
// be logging wrong serviceId and sessionId due to an incorrect contextId.
// So, LIVE_SESSION_INFO stores the critical information related to the
// current LIVE playback session which is accessed when a LIVE STOP is seen.
typedef struct _LIVE_SESSION_ID_INFO
{
    UBYTE serviceInfo[MAX_TRIPLET_SIZE];
    UBYTE sessionIdInfoMsg[LOGGER_SESSION_ID_LENGTH];
} LIVE_SESSION_INFO;

static LIVE_SESSION_INFO liveSessionInfo = {{0}, {0}};

static SESSION_INFO sessionInfo[MAX_NO_OF_PLAYER_SESSION] = {{{0}}};

// PLAY event is seen coming twice for LOCAL RECORDING PLAYBACK.
// So this is logged only once.
// TODO: (rajatpai) Investigate why this event is seen twice.
static bool playEventHandled = FALSE;

static BOOLEAN isPaused = FALSE;

/* In case of thumbnail scrubbing, media will be in PAUSE when thumbnail
 * seek starts. So storing the Pause position in the variable, which can
 * be used in SKIP_FORWARD/SKIP_BACKWARD events to log as the position
 * from which the playback was skipped forward/backward into ivpa.
 */
static LONG f_skipStartPosition;

/* Used to send the linear Switch IN/OUT Notifications */
static XCONNECTION f_live_switch_in_xconn = -1;

/* This timer is used to dispatch SWITCH OUT when component status is
 * CS_AWAITING_CW_VALID and CS_RUNNING has not arrived.
 */
static TIMEUTIL_TIMER f_control_word_wait_timer = {0, NULL, NULL};

/* This flag is used to differentiate IRE:xxx errors(Fatal/Non Fatal).
 * During playback (this flag sets to TRUE) when IRE comes,
 * then it is Non Fatal. If IRE arrives before the Video started,
 * then it is Fatal.
 */
static BOOLEAN isVideoPresented = FALSE;

static void PlatformCallback(MEDIAPLAYER_CLIENT_HANDLE clientHandle,
                                    MEDIAPLAYER_NOTIFY_PAYLOAD* payload);

/* Map errors received from Mediaplayer to its string version while also
 * determining if the error is DRM-related and if it is fatal.
 */
static const char* MapMPErrorsToString(_in_ MEDIAPLAYER_ERR_REASON errReason,
                                       _out_ int *isDRMError, _out_ int *isFatal,
                                       _out_ eNWErrorReason *nwReason, _out_ int *httpCode,
                                       _out_ eErrorCategory *errCategory);

/* Create Mediaplayer error string seen during VOD playback. The error
 * string consists Network error reason, Error code and Error reason string.
 * Refer VOD failure sheet in the latest Media playback error_code XL
 * for more details.
 */
static void CreateErrorString(_in_ MEDIAPLAYER_ERROR_REASON_DATA errorReasonData,
                    _out_ const char *errorStr, _out_ const char *errorStrEx);

static void NotifyStopEx(MEDIAPLAYER_STATE_PLAY_STOP_DATA* playStopData);

static STATUS InitAlternatelanguageCode(void);

static void MatchLanguageCode(char* lang_code);

static STATUS GetServiceNameForContentId(_in_ UBYTE *content_id, UBYTE *serviceName, USHORT *serviceNameLength);

static void MapAudioComponentTypeToString(_in_ AUDIO_COMPONENT_TYPE type,
                                          _out_ char* audioType)
{
    if(NULL != audioType)
    {
        switch (type)
        {
            case AC3_AUDIO:
                strncpy_s((char *)audioType, AUDIO_COMPONENT_TYPE_LENGTH,
                          (const char *)AUDIO_DOLBY, sizeof(AUDIO_DOLBY));
                break;
            case AC3_PLUS_AUDIO:
                strncpy_s((char *)audioType, AUDIO_COMPONENT_TYPE_LENGTH,
                  (const char *)AUDIO_DOLBY_PLUS, sizeof(AUDIO_DOLBY_PLUS));
                 break;
            case MPEG_TWO_AAC_AUDIO:
                strncpy_s((char *)audioType, AUDIO_COMPONENT_TYPE_LENGTH,
                          (const char *)AUDIO_AAC, sizeof(AUDIO_AAC));
                break;
            case MPEG_FOUR_AAC_AUDIO:
                 strncpy_s((char *)audioType, AUDIO_COMPONENT_TYPE_LENGTH,
                          (const char *)AUDIO_HE_AAC, sizeof(AUDIO_HE_AAC));
                break;
            case MPEG_ONE_AUDIO:
            case MPEG_TWO_AUDIO:
            case MPEG_FOUR_AUDIO:
            /* Mostly code wouldnt land over here, because in NO AUDIO case
                                        no of audio tracks would be zero */
            case NO_AUDIO:
            default:
                 strncpy_s((char *)audioType, AUDIO_COMPONENT_TYPE_LENGTH,
                          (const char *)AUDIO_MPEG, sizeof(AUDIO_MPEG));
                break;
        }

        LOGGER_DBG(("type[%d] audioType[%s]", type, audioType));
    }
}

static void GetTVModelName(_out_ char* tvModelName)
{
    DIAGNOSTIC_PARAMETER diag_param = {{0}};

    if(NULL != tvModelName)
    {
        diag_param.eedid_diags.name = tvModelName;
        if(OK != ENGAPIDiagnosticsGetEDIDDiagnostics(&diag_param))
        {
            LOGGER_ERROR_DBG(("ENGAPIDiagnosticsGetEDIDDiagnostics failed "));
        }
        else
        {
            LOGGER_DBG(("TV Model Name[%s]", tvModelName));
        }
    }
}

/* If the retrieval of default audio or subtitle information of an asset fails,
 * this function is used to retrieve the system default audio and subtitle info.
 */
static void RetrievePreferredAudioOrSubtitleLangInfo(
                        _in_ const TrackType trackType,
                        _out_ char* langInfo)
{
    STATUS status = ERROR;
    ISO639 isoLang = {{0}};
    char langStr[LANG_CODE_STR_LEN + 1] = {0};

    switch(trackType)
    {
        case TrackTypeAudio:
            status = ENGAPIStorageGetPreferenceLanguage(
                                    LANG_TYPE_AUDIO, PREF1_LANG, &isoLang);
            if (OK == status)
            {
                strncpy_s((char *)langStr, LANG_CODE_STR_LEN + 1,
                          (const char *)isoLang.lang, sizeof(isoLang.lang));
                LOGGER_DBG(("AUDIO::lang [%s] \n", langStr));
                snprintf((char*)langInfo, LANG_LOG_LENGTH, "%s%s",
                                                        "#lang=", langStr);
            }
            else
            {
                LOGGER_ERROR_DBG(("ENGAPIStorageGetPreferenceLanguage " \
                                            "failed for LANG_TYPE_AUDIO"));
            }
            break;

        case TrackTypeText:
            status = ENGAPIStorageGetPreferenceLanguage(
                                 LANG_TYPE_SUBTITLE, PREF1_LANG, &isoLang);
            if (OK == status)
            {
                strncpy_s((char *)langStr, LANG_CODE_STR_LEN + 1,
                          (const char *)isoLang.lang, sizeof(isoLang.lang));
                LOGGER_DBG(("SUBTITLE::lang [%s] \n", langStr));
                snprintf((char*)langInfo, LANG_LOG_LENGTH, "%s%s",
                                            "#subtitleLanguage=", langStr);
            }
            else
            {
                LOGGER_ERROR_DBG(("ENGAPIStorageGetPreferenceLanguage " \
                                         "failed for LANG_TYPE_SUBTITLE"));
            }
            break;

        case TrackTypeVideo:
        default:
            LOGGER_ERROR_DBG(("Invalid case!"));
            break;
    }

}

/* Returns the audio and subtitle language information which is set as default
 * for an asset.
 */
static void RetrieveActiveAudioAndSubtitleLangInfo(
                        _in_ MEDIAPLAYER_NOTIFY_PAYLOAD payload,
                        _out_ char* audioFormatInfo,
                        _out_ char* audioLangInfo,
                        _out_ char* subLangInfo)
{
    LOGGER_ENTRY_DBG();

    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE streamType = STREAM_TYPE_NONE;
    USHORT activeId  = 0xFF; /* Invalid index */
    MEDIAPLAYER_AUDIO_TACK_INFO audioTrackInfo = {0};
    MEDIAPLAYER_TEXT_TRACK_INFO textTrackInfo = {0};
    NVRAM_GENERAL_SETTINGS_EX generalSettings = {0};
    SUBTITLE_USER_PREF subtPref = PREF_ENABLE_NONE;
    USHORT subtitleCount = 0;
    STATUS statusAudioLang = ERROR;
    STATUS statusSubLang = ERROR;
    char audioType[AUDIO_COMPONENT_TYPE_LENGTH] = {0};
    int diff = 0;
    size_t sizeN = 0;

    if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(
                                      payload.context_id, &xconn, &streamType))
    {
        LOGGER_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx failed! " \
                            "Getting preferred languages..."));
        RetrievePreferredAudioOrSubtitleLangInfo(TrackTypeAudio, audioLangInfo);
        RetrievePreferredAudioOrSubtitleLangInfo(TrackTypeText, subLangInfo);
        return;
    }

    // Retrieve audio language information.
    statusAudioLang = ENGAPIStreamGetActiveAudioTrack(&activeId, xconn);
    statusAudioLang = ENGAPIMEDIAPLAYERGetAudioTrackInfo(
                            payload.session_handle, activeId, &audioTrackInfo);

    if (OK == statusAudioLang)
    {
        LOGGER_DBG(("AUDIO::lang [%s]", audioTrackInfo.language));
        sizeN = strnlen_s((const char*)audioTrackInfo.language, LANG_CODE_STR_LEN);
        if (ERR_IS_OK(strncmp_s((char*)audioTrackInfo.language,
                                          LANG_CODE_STR_LEN, "", sizeN, &diff))
            && (!diff))
        {
            /* Some assets return an empty string for audio language.
             * In these cases, log 'unk' - unknown - as the audio language.
             */
            snprintf((char*)audioLangInfo, LANG_LOG_LENGTH, "%s", "#lang=unk");
        }
        else
        {
            snprintf((char*)audioLangInfo, LANG_LOG_LENGTH, "%s%s",
                                            "#lang=", audioTrackInfo.language);
        }
        // Get Audio component Type
        LOGGER_DBG(("AUDIO::comp type [%d]", audioTrackInfo.audio_comp_type));
        if(audioTrackInfo.audio_comp_type == NO_AUDIO)
        {
            snprintf((char*)audioFormatInfo, LANG_LOG_LENGTH, "%s", "#audioFormat=unk");
        }
        else
        {
            MapAudioComponentTypeToString(audioTrackInfo.audio_comp_type, audioType);
            snprintf((char*)audioFormatInfo, LANG_LOG_LENGTH, "%s%s",
                                      "#audioFormat=", audioType);
        }
    }
    else
    {
        LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackInfo failed for " \
                                "LANG_TYPE_AUDIO. Filling preferred lang"));
        RetrievePreferredAudioOrSubtitleLangInfo(TrackTypeAudio, audioLangInfo);
    }

    /* Retrieve subtitle information. If subtitle preference is set to 'None'
     * from settings, log 'off' else log the preferred subtitle language.
     */
    if (OK != STORAGE_API_GetGeneralSettingsEx(&generalSettings))
    {
        LOGGER_ERROR_DBG(("STORAGE_API_GetGeneralSettingsEx failed."));
        return;
    }
    else
    {
        subtPref = (SUBTITLE_USER_PREF)generalSettings.subtitle_preference;
        LOGGER_DBG(("STORAGE_API_GetGeneralSettingsEx: subtPref[%d]", subtPref));

        statusSubLang = ENGAPIStreamGetSubtitleTrackCount(&subtitleCount, xconn);
        if ((statusSubLang == XSTATUS_OK) && (subtitleCount > 0))
        {
            if (subtPref == PREF_ENABLE_NONE)
            {
                 snprintf((char*)subLangInfo, LANG_LOG_LENGTH,
                                             "%s", "#subtitleLanguage=off");
            }
            else
            {
                statusSubLang = ENGAPIStreamGetActiveSubtitleTrack(&activeId, xconn);
                statusSubLang = ENGAPIMEDIAPLAYERGetTextTrackInfo(
                             payload.session_handle, activeId, &textTrackInfo);
                if (OK == statusSubLang)
                {
                    LOGGER_DBG(("SUBTITLE::lang [%s] \n", textTrackInfo.language));
                    snprintf((char*)subLangInfo, LANG_LOG_LENGTH, "%s%s",
                                 "#subtitleLanguage=", textTrackInfo.language);
                }
                else
                {
                    LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetTextTrackInfo failed for " \
                                "LANG_TYPE_SUBTITLE. Filling preferred lang"));
                    RetrievePreferredAudioOrSubtitleLangInfo(TrackTypeText, subLangInfo);
                }
            }
        }
    }
    LOGGER_EXIT_DBG();
}

/* Get the sessionId message for a playback session given the contentID.
 * contentType is replaced with a different value only during TSTV scenarios
 * i.e. RESTART or CATCHUP.
 */
static void RetrieveSessionInfo(_in_ UBYTE* contentId,
                                _out_ UBYTE* contentType,
                                _out_ UBYTE* sessionIdInfoMsg)
{
    LOGGER_ENTRY_DBG();

    int index = 0;
    int diff = 0;
    size_t sizeN = 0;
    bool sessionIdFound = FALSE;

    for(index = 0; index < MAX_NO_OF_PLAYER_SESSION; index++)
    {
         sizeN = strnlen_s((const char*)contentId, MEDIAPLAYER_MAX_URL_LENGTH);
         LOGGER_DBG(("contentId [%s] sessionInfo[index].url: [%s]\n",
                                           contentId, sessionInfo[index].url));

         if (sizeN == 0)
            continue;

        if (ERR_IS_OK(strncmp_s((char*)contentId, MEDIAPLAYER_MAX_URL_LENGTH,
                                (char*) sessionInfo[index].url, sizeN, &diff))
            && (diff == 0))
        {
            LOGGER_DBG(("Session ID for %s playback: [%s]\n",
                sessionInfo[index].contentType, sessionInfo[index].sessionId));

            snprintf((char*)sessionIdInfoMsg, LOGGER_SESSION_ID_LENGTH,
                       "%s%s", "#sessionId=", sessionInfo[index].sessionId);

            sizeN = strnlen_s((char*)sessionInfo[index].contentType,
                                                          CONTENT_TYPE_LENGTH);
            if (ERR_IS_NOTOK(strncpy_s((char*)contentType, CONTENT_TYPE_LENGTH,
                  (char*)sessionInfo[index].contentType, sizeN)))
            {
                LOGGER_ERROR_DBG(("Strncpy of content type failed!"));
            }

            sessionIdFound = TRUE;
            break;
        }
    }

    if (!sessionIdFound)
        LOGGER_ERROR_DBG(("Session Id not found!"));

    LOGGER_EXIT_DBG();
}

/* Get the contentInstanceId message for a playback session given the contentIdentifier,
 * which is essentially the playback URL.
 * ContentInstanceId is available only for playback over HTTP i.e. VOD/RESTART/CATCHUP/CDVR.
 */
static void RetrieveContentInstanceId(_in_ UBYTE* contentIdentifier,
                               _out_ UBYTE* instanceIdInfoMsg)
{
    LOGGER_ENTRY_DBG();

    int index = 0;
    int diff = 0;
    size_t sizeN = 0;

    for(index = 0; index < MAX_NO_OF_PLAYER_SESSION; index++)
    {
         sizeN = strnlen_s((const char*)contentIdentifier, MEDIAPLAYER_MAX_URL_LENGTH);
         LOGGER_DBG(("contentIdentifier [%s] sessionInfo[index].url: [%s]\n",
                                           contentIdentifier, sessionInfo[index].url));

         if (sizeN == 0)
            continue;

        if (ERR_IS_OK(strncmp_s((char*)contentIdentifier, MEDIAPLAYER_MAX_URL_LENGTH,
                                (char*)sessionInfo[index].url, sizeN, &diff))
            && (diff == 0))
        {
            LOGGER_DBG(("ContentInstanceId for %s playback: [%s]\n",
                sessionInfo[index].contentType, sessionInfo[index].contentInstanceId));
            snprintf((char*)instanceIdInfoMsg, CONTENT_INSTANCE_ID_INFO_MSG_LENGTH,
                      "%s%s", "#contentId=", sessionInfo[index].contentInstanceId);
            break;
        }
    }

    LOGGER_EXIT_DBG();
}

static STATUS OnControlWordWaitTimerTimeout(_in_ TIMEUTIL_TIMER *timer)
{
    LOGGER_DBG(("Timer expired!"));

    if (f_live_switch_in_xconn != -1)
    {
        /* Control word not received within interval */
        LOGGER_DBG(("Control word still not received. Sending switch OUT!"));
        f_live_switch_in_xconn = -1;
        NotifyLoggingEvent("CHANNEL_SWITCH", "SWITCH_OUT", INFO, "");
    }
    else
    {
        LOGGER_DBG(("Xconn is -1. NOT sending switch OUT."));
    }

    return OK;
}

static void ClearControlWordWaitTimer(void)
{
    LOGGER_DBG(("Clearing control word wait timer!"));
    TIMEUTIL_ClearTimer(&f_control_word_wait_timer);
}

static void SetControlWordWaitTimer(void)
{
    LOGGER_DBG(("Setting timer interval of [%d] for control word wait timer!", CONTROL_WORD_WAIT_TIMEOUT));

    f_control_word_wait_timer.delay = (ULONG) CONTROL_WORD_WAIT_TIMEOUT;
    f_control_word_wait_timer.timer_proc = (TIMEUTIL_TIMER_PROC) OnControlWordWaitTimerTimeout;

    TIMEUTIL_SetTimer(&f_control_word_wait_timer);
}

void NotifySignalFailure(void)
{
    LOGGER_DBG(("f_live_switch_in_xconn [%d]", f_live_switch_in_xconn));

    if (f_live_switch_in_xconn != -1)
    {
        /* Signal failure case */
        LOGGER_DBG(("Signal LOST. Sending switch OUT!"));
        f_live_switch_in_xconn = -1;
        NotifyLoggingEvent("CHANNEL_SWITCH", "SWITCH_OUT", INFO, "");
    }
    else
    {
        LOGGER_DBG(("Conditions not met. NOT sending switch OUT."));
    }
}

static void ComponentOnStatusCallback(void * payload)
{
    PL_COMPONENT_STATUS * pl = NULL;
    CONTEXT_ID contextId = CONTEXT_ID_INVALID;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconnection = 0;
    STREAM_TYPE streamType = 0;
    STATUS status = ERROR;
    XCONNTYPE connType = XCONNTYPE_NULL_CONSUMER;
    TUNING_STATUS tuningStatus = TUNING_STATUS_NOT_AVAILABLE;
    DVB_SERVICE_INFO servInfo = {0};
    LOCATOR servLoc = {0};
    STATUS apiStatus = ERROR;
    USHORT serviceNameLength = MAX_DVB_TITLE;
    UBYTE serviceName[MAX_DVB_TITLE + 1] = {0};
    UBYTE msg[SWITCH_IN_LOG_LENGTH] = {0};
    LOCATOR currentServiceLoc = {0};
    SERVICE_TYPE serviceType = 0;

    LOGGER_ENTRY_DBG();

    if (payload != NULL)
    {
        pl = (PL_COMPONENT_STATUS * ) payload;

        if (pl->component == CT_VIDEO)
        {
            LOGGER_DBG(("Got CT_VIDEO for payload xconn : %ld & COMPONENT_STATUS : %ld & f_live_switch_in_xconn : %ld",
                pl->xconnection, pl->status, f_live_switch_in_xconn));

            if ((pl->status == CS_RUNNING) || (pl->status == CS_NOT_RUNNING) || (pl->status == CS_AWAITING_CW_VALID))
            {
                ENGAPIContextGetPrimaryContextID(&contextId);
                xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(contextId, &xconnection, &streamType);
                if (xstatus != XSTATUS_OK)
                {
                    LOGGER_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx FAILED! Returning..."));
                    return;
                }

                LOGGER_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo streamType : %d & xconnection : %d ", streamType, xconnection));

                APPBASE_GetLocatorFromServiceReference(&pl->service_ref, &servLoc);
                status = ENGAPIDvbSimGetServiceInfo(&servLoc, &servInfo);
                if (status != OK)
                {
                    LOGGER_DBG(("ENGAPIDvbSimGetServiceInfo FAILED! Returning..."));
                    return;
                }

                LOGGER_DBG(("Channel Number : %d ", servInfo.pseudo_ch));
            }

            if (pl->status == CS_RUNNING)
            {
                LOGGER_DBG(("CS_RUNNING state!"));
                ClearControlWordWaitTimer();

                /* Channel Register Switch IN: */
                status = APIGetXConnectionType(pl->xconnection, &connType);
                if ((status == OK) && (connType == XCONNTYPE_LIVE_VIEWING) && (servInfo.pseudo_ch < CLIENT_GetFTABaseChannelNumber()))
                {
                    apiStatus = ENGAPIDvbSimGetServiceName(&servLoc, serviceName, &serviceNameLength);

                    snprintf((char * ) msg, SWITCH_IN_LOG_LENGTH, "%s%d%s%s", "#lcn=", servInfo.pseudo_ch, "#serviceName=", serviceName);
                    /* Linear Channel only required for posting 'Switch In' */
                    LOGGER_DBG(("Register Channel Switch IN to be called for xconnection : %d ", pl->xconnection));
                    f_live_switch_in_xconn = pl->xconnection;

                    NotifyLoggingEvent("CHANNEL_SWITCH", "SWITCH_IN", INFO, msg);
                }
            }
            else if (pl->status == CS_NOT_RUNNING && f_live_switch_in_xconn != -1)
            {
                LOGGER_DBG(("CS_NOT_RUNNING state!"));

                /* Channel Register Switch OUT */
                if (streamType == STREAM_TYPE_LIVE)
                {
                    xstatus = ENGAPITransportStreamGetContextCurrentTuningStatus(contextId, &tuningStatus);

                    if (tuningStatus != TUNING_STATUS_LOCKED) {
                        /* Signal Lost on current service */
                        LOGGER_DBG(("Tuner not locked. Register Channel Switch OUT to be called for xconnection : %d ", xconnection));
                        f_live_switch_in_xconn = -1;
                        NotifyLoggingEvent("CHANNEL_SWITCH", "SWITCH_OUT", INFO, "");
                    }
                    else if (xconnection == XCONNECTION_INVALID)
                    {
                        /* Linear to VOD/OTT */
                        LOGGER_DBG(("xconn Invalid. Register Channel Switch OUT to be called for xconnection : %d ", xconnection));
                        f_live_switch_in_xconn = -1;
                        NotifyLoggingEvent("CHANNEL_SWITCH", "SWITCH_OUT", INFO, "");
                    }
                    else
                    {
                        // Retrieve service type to determine if an interactive app (e.g. BMail) is launched.
                        ENGAPIStreamStateGetServiceLocator(xconnection, &currentServiceLoc);

                        LOGGER_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo decoding_service :" \
                            " service_id [%d] transport_stream_id [%d] original_network_id [%d] ",
                            currentServiceLoc.loc.srv_ref.service_id, currentServiceLoc.loc.srv_ref.transport_stream_id,
                            currentServiceLoc.loc.srv_ref.original_network_id));

                        APIServiceType(&currentServiceLoc.loc.srv_ref, &serviceType);
                        LOGGER_DBG(("Current service type - dec: [%d] hex:[%x]", serviceType, serviceType));

                        if (SRVC_TYPE_PURE_INTERACTIVE == serviceType)
                        {
                            // BMail or other iTV app launched.
                            LOGGER_DBG(("BMail or other iTV app launched."\
                                " Register Channel Switch OUT to be called for xconnection : %d ", xconnection));
                            f_live_switch_in_xconn = -1;
                            NotifyLoggingEvent("CHANNEL_SWITCH", "SWITCH_OUT", INFO, "");
                        }
                        else
                        {
                            /* Ignore - Normal Channel Zap*/
                            LOGGER_DBG(("Stream type LIVE. Ignore tuningStatus : %d & xconnection : %d ", tuningStatus, xconnection));
                        }
                    }
                }
            }
            else if (pl->status == CS_AWAITING_CW_VALID)
            {
                /* Channel Register Switch OUT */
                LOGGER_DBG(("CS_AWAITING_CW_VALID state!"));

                /* 1. On the fly CA errors like CA4, CA6, CA14 while Video is running */
                if (f_live_switch_in_xconn == pl->xconnection)
                {
                    LOGGER_DBG(("Waiting for control word. Register Channel Switch OUT to be called for xconnection : %d ", xconnection));
                    f_live_switch_in_xconn = -1;
                    NotifyLoggingEvent("CHANNEL_SWITCH", "SWITCH_OUT", INFO, "");
                }
                /* 2. Scrambled to FTA */
                else if (f_live_switch_in_xconn != -1 && servInfo.pseudo_ch >= CLIENT_GetFTABaseChannelNumber())
                {
                    LOGGER_DBG(("Switching to FTA. Register Channel Switch OUT to be called for xconnection : %d ", xconnection));
                    f_live_switch_in_xconn = -1;
                    NotifyLoggingEvent("CHANNEL_SWITCH", "SWITCH_OUT", INFO, "");
                }
                /* 3. Tuning to services that throw CA errors like CA4, CA6, CA14 */
                else
                {
                    LOGGER_DBG(("Waiting for control word on tuned service. Register Channel Switch OUT to be called for xconnection : %d ", xconnection));
                    ClearControlWordWaitTimer();
                    LOGGER_DBG(("Starting signal lock wait timer!"));
                    SetControlWordWaitTimer();
                }
            }
        }
    }
    else
    {
        LOGGER_ERROR_DBG(("Component status NULL payload!!!!"));
    }
    LOGGER_EXIT_DBG();

    return;
}

void GetStreamingSessionIdforRB(UBYTE* sessionId, UBYTE* contentId)
{
    LOGGER_ENTRY_DBG();

    int index;
    int diff = 0;
    size_t sizeN = 0;

    if ((sessionId == NULL) || (contentId == NULL))
        return;

    for (index = 0; index < MAX_NO_OF_PLAYER_SESSION; index++)
    {
        sizeN = strnlen_s((const char*)contentId, MEDIAPLAYER_MAX_URL_LENGTH);

        if (ERR_IS_OK(strncmp_s((char*)contentId, MEDIAPLAYER_MAX_URL_LENGTH,
                                (char*) sessionInfo[index].url, sizeN, &diff))
            && (!diff))
        {
            sizeN = strnlen_s((char*)sessionInfo[index].sessionId,
                                                     LOGGER_SESSION_ID_LENGTH);
            if (ERR_IS_NOTOK(
                    strncpy_s((char*)sessionId, LOGGER_SESSION_ID_LENGTH,
                              (char*)sessionInfo[index].sessionId, sizeN)))
                LOGGER_ERROR_DBG(("Strncpy of sessionId failed!"));
        }
        else
        {
            LOGGER_ERROR_DBG(("Either strncmp_s of contentId failed OR " \
                 "Session Id[%s] is invalid!.", sessionInfo[index].sessionId));
        }
    }

    LOGGER_EXIT_DBG();
}

/* This function returns the DVB triplet (dvb://onid.tsid.serviceid)
 * as serviceInfo and contentId (dvb://onid.tsid.serviceid.eventid)
 * as contentIdInfo for a recording given
 * the contentIdentifier (PEL:PVR://<prog_id>).
 */
static void RetrieveDVBTripletAndContentId(
                        _in_ UBYTE* contentType, _in_ UBYTE* contentIdentifier,
                        _out_ UBYTE* serviceInfo, _out_ UBYTE* contentIdInfoMsg)
{
    LOGGER_ENTRY_DBG();

    size_t sizeN = 0;
    int diff = 0;

    sizeN = strnlen_s((const char*)contentType, CONTENT_TYPE_LENGTH);

    // For RECORDING: fill contentIdInfoMsg with DVB triplet and event id.
    if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                            "RECORDING", sizeN, &diff))
        && (!diff))
    {
        GetDVBTripletAndContentId(contentIdentifier,
                                  serviceInfo, contentIdInfoMsg);
    }
    // For LIVE: DVB triplet (which is the contentIdentifier) is logged as serviceInfo.
    else if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                                "LIVE", sizeN, &diff))
            && (!diff))
    {
        sizeN = strnlen_s((const char*)contentIdentifier, MAX_TRIPLET_SIZE);
        if (ERR_IS_NOTOK(strncpy_s((char*)serviceInfo, MAX_TRIPLET_SIZE,
                                   (char*)contentIdentifier, sizeN)))
        {
            LOGGER_ERROR_DBG(("Strncpy of serviceInfo failed!"));
        }

    }
    /* For VOD: ContentInstanceId needs to be logged for contentIdInfoMsg.
     * Retrieve the same using contentIdentifier.
     */
    else
    {
        RetrieveContentInstanceId(contentIdentifier, contentIdInfoMsg);
    }

    LOGGER_DBG(("serviceInfo = [%s] contentIdInfoMsg = [%s]",
                                                serviceInfo, contentIdInfoMsg));
    LOGGER_EXIT_DBG();
}

static void EpochTimeConverter(char* buffer, XULONG time)
{
    struct tm*  ts = NULL;

    // Get time in seconds from 1 January, 1970 in UTC.
    ts = gmtime((const time_t*)&time);

    if (ts != NULL)
    {
        // Date should be in ISO 8601 UTC format: "yyyy-MM-dd'T'hh:mm:ss.fffZ"
        // Milliseconds field is unavailable with gmtime(), so use ms = 0.
        strftime(buffer, UTC_DATE_FORMAT_LENGTH, "%Y-%m-%dT%H:%M:%S.000Z", ts);
    }
}

static void SetRecordTimeInfoMsg(UBYTE* contentId, char* recordTimeInfoMsg)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR eventLocator = {0};
    XTV_EVENT_RECORD_TIME_INFO recordTimeInfo = {0};
    char startTime[UTC_DATE_FORMAT_LENGTH] = {0};
    char endTime[UTC_DATE_FORMAT_LENGTH] = {0};

    // For a recording, contentId is of the form "PEL:PVR://<xtv_prog_id>".
    // So, we parse the xtv_prog_id to retrieve the relevant timing info.
    (eventLocator.loc).xtv_prog_id = atoi((char*)contentId +
                                     strlen(MEDIAPLAYER_PVR_CONTENT_PREFIX_2));
    xstatus = LPS_API_GetXTVEventRecordTimeInfo(&eventLocator,
                                                &recordTimeInfo);

    // XTV_EVENT_RECORD_TIME_INFO contains only the start time (in s)
    // and duration (in ms).
    recordTimeInfo.xtv_event_record_duration =
                      recordTimeInfo.xtv_event_record_duration/1000;
    EpochTimeConverter(startTime,
                       recordTimeInfo.xtv_event_record_start_time);
    EpochTimeConverter(endTime,
                       recordTimeInfo.xtv_event_record_start_time +
                       recordTimeInfo.xtv_event_record_duration);

    LOGGER_DBG(("xtv_prog_id = [%d] recordStartTime = [%s] " \
                "recordEndTime = [%s] recordDuration = [%d]",
                (eventLocator.loc).xtv_prog_id, startTime, endTime,
                recordTimeInfo.xtv_event_record_duration));

    snprintf((char*) recordTimeInfoMsg, MAX_RECORD_TIME_INFO_MSG_LENGTH,
              "%s%s%s%s%s%ld", "#recordStartTime=", startTime,
              "#recordEndTime=", endTime, "#recordDuration=",
              recordTimeInfo.xtv_event_record_duration);

    (void) xstatus; // cast to void to remove unused-but-set-variable warning.
}

/****************...BITRATE SWITCH related logging BEGIN...****************/
void NotifyBitrateChange(int decoderChunkBitrate)
{
    LOGGER_ENTRY_DBG();

    UBYTE vodType[CONTENT_TYPE_LENGTH] = {0};
    UBYTE contentInstanceIdInfoMsg[CONTENT_INSTANCE_ID_INFO_MSG_LENGTH] = {0};
    UBYTE sessionIdInfoMsg[LOGGER_SESSION_ID_LENGTH] = {0};
    char msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};

    // check if f_vodContentId is a valid string.
    if ((f_vodContentId != NULL) &&
          (strnlen_s((char*)f_vodContentId, MEDIAPLAYER_MAX_URL_LENGTH) != 0))
    {
        RetrieveContentInstanceId(f_vodContentId, contentInstanceIdInfoMsg);
        RetrieveSessionInfo(f_vodContentId, vodType, sessionIdInfoMsg);

        // convert bitrate to kbps.
        decoderChunkBitrate = decoderChunkBitrate/KILOBYTE_CONVERSION_FACTOR;

        LOGGER_DBG(("NotifyBitrateChange: VOD Type [%s] bitrate [%d] [%s] ",
                            vodType, decoderChunkBitrate, sessionIdInfoMsg));

        snprintf((char*)msg, MEDIAPLAYER_MAX_BLOB_LENGTH, "%s%s%s%s%d%s",
                        "#contentType=", vodType, contentInstanceIdInfoMsg,
                        "#bitRate=", decoderChunkBitrate,
                        sessionIdInfoMsg);

         NotifyLoggingEvent("MEDIA_PLAYBACK", "BITRATE_SWITCH", INFO, msg);
    }
    else
    {
        LOGGER_DBG(("VOD content ID not known!"));
    }

    LOGGER_EXIT_DBG();
}
/****************....BITRATE SWITCH related logging END....****************/

/****************....TRACK CHANGE related logging BEGIN....****************/
void NotifyTrackChange(MEDIAPLAYER_SESSION_HANDLE session_handle, CONTEXT_ID context_id,
                       TrackType trackType, USHORT trackId)
{
    LOGGER_ENTRY_DBG();

    UBYTE playType[CONTENT_TYPE_LENGTH] = {0};
    UBYTE *contentId = NULL;
    UBYTE serviceInfo[MAX_TRIPLET_SIZE] = {0};
    UBYTE contentIdInfoMsg[CONTENT_ID_INFO_MSG_LENGTH] = {0};
    UBYTE sessionIdInfoMsg[LOGGER_SESSION_ID_LENGTH] = {0};
    UBYTE msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};
    UBYTE eventType[PLAYBACK_EVENT_LENGTH] = {0};
    UBYTE langInfoMsg[LANG_LOG_LENGTH + AUDIO_COMPONENT_TYPE_LENGTH] = {0};
    char audioType[AUDIO_COMPONENT_TYPE_LENGTH] = {0};
    STATUS status = ERROR;
    int diff = 0;
    char *retVal = NULL;
    size_t sizeN = 0;
    BOOLEAN vodPlayback = FALSE; // to determine whether serviceInfo must be logged.
    CONTEXT_ID primary_ctx_id = CONTEXT_ID_INVALID;

    LOGGER_DBG(("TrackType[%d] TrackId [%d]\n", trackType, trackId));

    if (OK != ENGAPIContextGetPrimaryContextID(&primary_ctx_id) || primary_ctx_id != context_id)
    {
        LOGGER_DBG(("Ignoring secondary context notifications"));
        return;
    }

    switch(trackType)
    {
        case TrackTypeText:
        {
            MEDIAPLAYER_TEXT_TRACK_INFO textTrackInfo = {0};
            status = ENGAPIMEDIAPLAYERGetTextTrackInfo(session_handle,
                                              trackId, &textTrackInfo);
            if (status != OK)
            {
                LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetTextTrackInfo "\
                                                 "Status is NOT OK!"));
                return;
            }
            LOGGER_DBG(("textTrackInfo.language [%s]\n",
                                              textTrackInfo.language));
            sizeN = strnlen_s("SUBTITLELANGUAGE_CHANGED",
                                            PLAYBACK_EVENT_LENGTH);
            strncpy_s((char*)eventType, PLAYBACK_EVENT_LENGTH,
                                    "SUBTITLELANGUAGE_CHANGED", sizeN);

            snprintf((char*)langInfoMsg, LANG_LOG_LENGTH, "%s%s",
                                  "#subtitleLanguage=", textTrackInfo.language);
        }
        break;

        case TrackTypeAudio:
        {
            MEDIAPLAYER_AUDIO_TACK_INFO audioTrackInfo = {0};
            status = ENGAPIMEDIAPLAYERGetAudioTrackInfo(session_handle,
                                               trackId, &audioTrackInfo);
            if (status != OK)
            {
                LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackInfo " \
                                                 "Status is NOT OK!"));
                return;
            }
            LOGGER_DBG(("audioTrackInfo.language [%s]\n", audioTrackInfo.language));
            LOGGER_DBG(("audioTrackInfo.audio_comp_type [%d]\n",
                                               audioTrackInfo.audio_comp_type));
            sizeN = strnlen_s("AUDIOLANGUAGE_CHANGED", PLAYBACK_EVENT_LENGTH);
            strncpy_s((char*)eventType, PLAYBACK_EVENT_LENGTH,
                                         "AUDIOLANGUAGE_CHANGED", sizeN);
            MapAudioComponentTypeToString(audioTrackInfo.audio_comp_type, audioType);
            MatchLanguageCode(&audioTrackInfo.language);
            snprintf((char*)langInfoMsg, LANG_LOG_LENGTH + AUDIO_COMPONENT_TYPE_LENGTH,
              "%s%s%s%s", "#lang=", audioTrackInfo.language, "#audioFormat=", audioType);
        }
        break;

        default:
            break;
    }

    contentId = APIMalloc(MEDIAPLAYER_MAX_URL_LENGTH);

    if(!contentId)
    {
        LOGGER_ERROR_DBG(("Allocation Failed for contentId"));
        return;
    }
    memset_s(contentId, MEDIAPLAYER_MAX_URL_LENGTH, 0, MEDIAPLAYER_MAX_URL_LENGTH);

    MEDIAPLAYER_GetCurrentContentId(contentId,MEDIAPLAYER_MAX_URL_LENGTH-1);
    LOGGER_DBG(("Current contentId [%s]\n", contentId));

    // Check if content is a recording.
    if (ERR_IS_OK(strncmp_s((char*)contentId, MEDIAPLAYER_MAX_URL_LENGTH,
                             MEDIAPLAYER_PVR_CONTENT_PREFIX_2,
                             strlen(MEDIAPLAYER_PVR_CONTENT_PREFIX_2), &diff))
        && (!diff))
    {
        sizeN = strnlen_s("RECORDING", CONTENT_TYPE_LENGTH);
        strncpy_s((char*)playType, CONTENT_TYPE_LENGTH, "RECORDING", sizeN);
    }
    else
    {
        if (ERR_IS_OK(
              strstr_s((char*)contentId, MEDIAPLAYER_MAX_URL_LENGTH,
                        "http", strlen("http"), &retVal)) && (retVal != NULL))
        {
            sizeN = strnlen_s("VOD", CONTENT_TYPE_LENGTH);
            strncpy_s((char*)playType, CONTENT_TYPE_LENGTH, "VOD", sizeN);
            vodPlayback = TRUE;
        }
        else
        {
            sizeN = strnlen_s("LIVE", CONTENT_TYPE_LENGTH);
            strncpy_s((char*)playType, CONTENT_TYPE_LENGTH, "LIVE", sizeN);
        }
    }

    RetrieveDVBTripletAndContentId((UBYTE*)playType, contentId,
                                    serviceInfo, contentIdInfoMsg);
    RetrieveSessionInfo(contentId, playType, sessionIdInfoMsg);

    snprintf((char*)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,"%s%s%s%s%s%s%s",
                       "#contentType=", playType,
                       (!vodPlayback ? "#serviceId=" : ""), (char*)serviceInfo,
                       (char*)contentIdInfoMsg, langInfoMsg, sessionIdInfoMsg);

    NotifyLoggingEvent("MEDIA_PLAYBACK", (char*)eventType, INFO, (char*)msg);

    if(contentId)
    {
        APIFree(contentId);
    }

    LOGGER_EXIT_DBG();
}
/****************.... TRACK CHANGE related logging END....****************/

static void CreateSessionIdForLinearPlayback(_in_ const char* url,
                                      _out_ char* linearPlaybackSessionId)
{
    UBYTE deviceId[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE linearPlaybackStartTime[UTC_DATE_FORMAT_LENGTH] = {0};

    /* for LINEAR playback,
     * sessionId should be: "local-dth-<device id>-<DVB triplet>-<timestamp>"
     */
    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetDeviceId(deviceId))
    {
        LOGGER_ERROR_DBG(("VWSS_UTIL_GetDeviceId Failed to get deviceID"));
    }

    EpochTimeConverter((char*) linearPlaybackStartTime, time(NULL));

    snprintf((char*) linearPlaybackSessionId, LOGGER_SESSION_ID_LENGTH,
              "local-dth-%s-%s-%s", deviceId, url, linearPlaybackStartTime);
}

/* Update Session Info for ABR Linear Streaming Session data and add the Live metadata
 * Info into the Output string to Notify for Logging service. */
static void UpdateABRLinearSessionInfo(_in_ STREAMING_SESSION_INFO *streamingSessionInfo,
                                                   _out_  char *abrLiveMetadataInfo)
{
    size_t sizeN = 0;

    sizeN = strnlen_s(streamingSessionInfo->channel_name,
                 MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH);
    if(ERR_IS_NOTOK(strncpy_s((char*)sessionInfo[CURRENT].channelName,
            MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH,
            streamingSessionInfo->channel_name, sizeN)))
    {
        LOGGER_ERROR_DBG(("Strncpy of channelName failed!"));
    }

    sizeN = strnlen_s(streamingSessionInfo->event_name,
                 MEDIAPLAYER_MAX_EVENT_NAME_LENGTH);
    if(ERR_IS_NOTOK(strncpy_s((char*)sessionInfo[CURRENT].eventName,
            MEDIAPLAYER_MAX_EVENT_NAME_LENGTH,
            streamingSessionInfo->event_name, sizeN)))
    {
        LOGGER_ERROR_DBG(("Strncpy of eventName failed!"));
    }
    snprintf((char *)abrLiveMetadataInfo, LOGGER_MAX_LIVE_METADATA_INFO_LENGTH,
          "%s%s%s%s", "#channelName=", streamingSessionInfo->channel_name,
          "#eventName=", streamingSessionInfo->event_name);

    /* For ABR linear will retain streamingSessionId as the sessionId
     * in the form of "abr-linear-xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx"
     */
    sizeN = strnlen_s(streamingSessionInfo->session_id, LOGGER_SESSION_ID_LENGTH);
    if(ERR_IS_NOTOK(strncpy_s((char*)sessionInfo[CURRENT].sessionId,
                              LOGGER_SESSION_ID_LENGTH,
                              (char*)streamingSessionInfo->session_id, sizeN)))
    {
        LOGGER_ERROR_DBG(("Strncpy of sessionId failed!"));
    }
}

void NotifyStreamingSessionObjectChange(_in_ STREAMING_SESSION_INFO *streamingSessionInfo)
{
    LOGGER_ENTRY_DBG();

    char abrLiveMetadataInfo[LOGGER_MAX_LIVE_METADATA_INFO_LENGTH] = {0};
    char sessionId[LOGGER_SESSION_ID_LENGTH] = {0};
    char tvModelName[EEDID_NAME_SIZE] = {0};
    char *diff = NULL;
    int idiff = 0;
    size_t sizeN = 0;
    char *msg = NULL;

    if ((NULL == streamingSessionInfo) ||
        ((NULL == streamingSessionInfo->session_id) &&
        (NULL == streamingSessionInfo->content_type) &&
        (NULL == streamingSessionInfo->content_id) &&
        (NULL == streamingSessionInfo->channel_name) &&
        (NULL == streamingSessionInfo->event_name) &&
        (NULL == streamingSessionInfo->url)))
    {
        return;
    }

    LOGGER_DBG(("url[%s] contentInstanceId [%s] contentType [%s] sessionId[%s] \
                 channelName [%s] eventName [%s]", streamingSessionInfo->url,
                 streamingSessionInfo->content_id, streamingSessionInfo->content_type,
                 streamingSessionInfo->session_id, streamingSessionInfo->channel_name,
                 streamingSessionInfo->event_name));

    // copy the current session information into prev
    memcpy_s(&sessionInfo[PREVIOUS], sizeof(SESSION_INFO),
             &sessionInfo[CURRENT], sizeof(SESSION_INFO));

     isVideoPresented = FALSE;

    // LINEAR (LIVE) playback.
    sizeN = strnlen_s((const char*)streamingSessionInfo->content_type, CONTENT_TYPE_LENGTH);
    if (ERR_IS_OK(strncmp_s((char*)streamingSessionInfo->content_type, CONTENT_TYPE_LENGTH,
                             "LINEAR", sizeN, &idiff)) && (!idiff))
    {
        // Overriding content_type to be LIVE for LINEAR sessions.
        strncpy_s((char*)streamingSessionInfo->content_type, CONTENT_TYPE_LENGTH,
                                               "LIVE", strlen("LIVE"));
        /* For Unicast mode, keeping session Id as "abr-linear-xx" is for Logging
           the Live session info into Conviva. Other modes(e.g. DTH, Multicast)
           the Live session info is not logging into Conviva. So the sessionId is
           replaced with locally generated sessionId in this case,
           which is used only for Analytics Logging. */
        if (DEPLOYMENT_MODE_UNICAST == ENGAPIStorageGetDeploymentMode())
        {
            UpdateABRLinearSessionInfo(streamingSessionInfo, abrLiveMetadataInfo);
        }
        else
        {
            // streamingSessionId is replaced with a locally generated sessionId.
            CreateSessionIdForLinearPlayback(streamingSessionInfo->url, sessionId);
            sizeN = strnlen_s(sessionId, LOGGER_SESSION_ID_LENGTH);
            if(ERR_IS_NOTOK(strncpy_s(
                    (char*)sessionInfo[CURRENT].sessionId, LOGGER_SESSION_ID_LENGTH,
                    sessionId, sizeN)))
            {
                LOGGER_ERROR_DBG(("Strncpy of sessionId failed!"));
            }

        }
    }
    else
    {
        sizeN = strnlen_s(streamingSessionInfo->session_id, LOGGER_SESSION_ID_LENGTH);
        if(ERR_IS_NOTOK(strncpy_s((char*)sessionInfo[CURRENT].sessionId,
                                  LOGGER_SESSION_ID_LENGTH,
                                  (char*)streamingSessionInfo->session_id, sizeN)))
        {
            LOGGER_ERROR_DBG(("Strncpy of sessionId failed!"));
        }
    }

    sizeN = strnlen_s((char*)streamingSessionInfo->content_type, CONTENT_TYPE_LENGTH);
    if(ERR_IS_NOTOK(strncpy_s(
         (char*)sessionInfo[CURRENT].contentType, CONTENT_TYPE_LENGTH,
         (char*)streamingSessionInfo->content_type, sizeN)))
    {
        LOGGER_ERROR_DBG(("Strncpy of contentType failed!"));
    }

    sizeN = strnlen_s(streamingSessionInfo->content_id,
                   MEDIAPLAYER_MAX_CONTENT_INSTANCE_ID_LENGTH);
    if(ERR_IS_NOTOK(strncpy_s((char*)sessionInfo[CURRENT].contentInstanceId,
            MEDIAPLAYER_MAX_CONTENT_INSTANCE_ID_LENGTH,
            streamingSessionInfo->content_id, sizeN)))
    {
        LOGGER_ERROR_DBG(("Strncpy of contentInstanceId failed!"));
    }

    sizeN = strnlen_s(streamingSessionInfo->url, MEDIAPLAYER_MAX_URL_LENGTH);
    if(ERR_IS_NOTOK(strncpy_s(
            (char*)sessionInfo[CURRENT].url, MEDIAPLAYER_MAX_URL_LENGTH,
            streamingSessionInfo->url, sizeN)))
    {
        LOGGER_ERROR_DBG(("Strncpy of url failed!"));
    }

    /* For playback over HTTP, report a create event to start Conviva session.
     * Meant especially for Conviva. For IVP-A, this event is ignored.
     */
    if (ERR_IS_OK(strstr_s((char*)streamingSessionInfo->url, MEDIAPLAYER_MAX_URL_LENGTH,
                            "http", strlen("http"), &diff))
        && (NULL != diff))
    {
        /* Get TV Version Name */
        GetTVModelName(tvModelName);
        sizeN = strnlen_s((char*)streamingSessionInfo->content_type, CONTENT_TYPE_LENGTH);
        sizeN += strnlen_s(streamingSessionInfo->content_id,
                       MEDIAPLAYER_MAX_CONTENT_INSTANCE_ID_LENGTH);
        sizeN += strnlen_s(streamingSessionInfo->session_id, LOGGER_SESSION_ID_LENGTH);
        sizeN += strnlen_s(sessionInfo[CURRENT].url, MEDIAPLAYER_MAX_URL_LENGTH);
        sizeN += strnlen_s(tvModelName, EEDID_NAME_SIZE);
        sizeN += strnlen_s(abrLiveMetadataInfo, (LOGGER_MAX_LIVE_METADATA_INFO_LENGTH));
        sizeN += 1; /*Add for null char */
        sizeN += 128; /* Accomodate total length of all keys ("#contentType=#contentId=#sessionId=#streamUrl=#tvModelName=") */

        msg = APIMalloc(sizeN);

        if (msg != NULL)
        {
            memset_s(msg, sizeN, 0, sizeN);

            LOGGER_DBG(("Triggering Conviva session creation for msg_size[%ld] contentType[%s], " \
                        " contentId[%s]", sizeN, streamingSessionInfo->content_type,
                            streamingSessionInfo->content_id));
            /* WARNING: while adding or modifying below tag key strings, make sure to allocate
             enough buffer - msg pointer and sizeN values properly. */
            snprintf((char *)msg, sizeN,
                      "%s%s%s%s%s%s%s%s%s%s%s", "#contentType=",
                      streamingSessionInfo->content_type,
                      "#contentId=", streamingSessionInfo->content_id,
                      "#sessionId=", streamingSessionInfo->session_id,
                      "#streamUrl=", sessionInfo[CURRENT].url,
                      "#tvModelName=", tvModelName, abrLiveMetadataInfo);

            NotifyLoggingEvent("MEDIA_PLAYBACK", "CREATE_CONVIVA_SESSION", INFO, msg);
            APIFree(msg);
        }
        else
        {
            LOGGER_ERROR_DBG(("Allocation Failed for MSG "));
        }
    }

    LOGGER_EXIT_DBG();
}

static STATUS GetServiceNameForContentId(_in_ UBYTE *content_id, UBYTE *serviceName, USHORT *serviceNameLength)
{
    STATUS status = ERROR;
    LOCATOR servLoc = {.loc_type = LOCATOR_TYPE_DVB_SERVICE, .origin_type = ORIGIN_TYPE_LOCAL};
    SERVICE_REF *srv_ref = &(servLoc.loc.srv_ref);
    int srv_ref_params_read = 0;

    do {
        srv_ref_params_read = sscanf((char *)content_id,"dvb://%hx.%hx.%hx",
                &srv_ref->original_network_id,
                &srv_ref->transport_stream_id,
                &srv_ref->service_id);

        /* expect to read onid, tsid, service id from given content_id */
        if (srv_ref_params_read != 3)
        {
            LOGGER_ERROR_DBG(("failed to read SERVICE_REF from content_id[%s], srv_ref_params_read[%d]",
                        content_id, srv_ref_params_read));
            break;
        }

        status =  ENGAPIDvbSimGetServiceName(&servLoc, serviceName, serviceNameLength);

        LOGGER_DBG(("content_id[%s], serviceName[%s]", content_id, serviceName));
    } while(false);

    return status;
}

void NotifyLiveStartSession(_in_ UBYTE *content_id, _in_ CONTEXT_ID context_id)
{
    LOGGER_ENTRY_DBG();
    char *msg = NULL;
    char* diff = NULL;
    CONTEXT_ID primary_ctx_id = CONTEXT_ID_INVALID;
    USHORT serviceNameLength = MAX_DVB_TITLE;
    UBYTE serviceName[MAX_DVB_TITLE + 1] = {0};

    if (OK != ENGAPIContextGetPrimaryContextID(&primary_ctx_id) || primary_ctx_id != context_id)
    {
        LOGGER_DBG(("Ignoring secondary context notifications"));
        return;
    }

    if (NULL != content_id)
    {
        msg = APIMalloc(2*MEDIAPLAYER_MAX_URL_LENGTH);

        if(!msg)
        {
            LOGGER_ERROR_DBG(("Allocation Failed for MSG "));
            return;
        }
        memset_s(msg, 2*MEDIAPLAYER_MAX_URL_LENGTH, 0, 2*MEDIAPLAYER_MAX_URL_LENGTH);

        LOGGER_DBG(("Triggering session creation for contentType[LIVE], " \
                    " contentId[%s]", content_id));

        /* MPLiveAgent is being used by both LIVE and PVR playback. So getting live start notification for both contentTypes
         * as LIVE. So parsing the content_id to identify whether the session is for LIVE/PVR playback
         */
        if (ERR_IS_OK(strstr_s((char*)content_id, MEDIAPLAYER_MAX_URL_LENGTH,
                            "PEL:PVR://", strlen("PEL:PVR://"), &diff))
        && (diff != NULL))
        {
            snprintf((char *)msg, 2*MEDIAPLAYER_MAX_URL_LENGTH,
                  "#contentType=RECORDING#contentId=%s", content_id);
        }
        else
        {
            if (OK == GetServiceNameForContentId(content_id, serviceName, &serviceNameLength))
            {
                snprintf((char *)msg, 2*MEDIAPLAYER_MAX_URL_LENGTH,
                        "#contentType=LIVE#contentId=%s#channelName=%s", content_id, serviceName);
            }
            else
            {
                snprintf((char *)msg, 2*MEDIAPLAYER_MAX_URL_LENGTH,
                        "#contentType=LIVE#contentId=%s", content_id);
            }
        }
        NotifyLoggingEvent("MEDIA_PLAYBACK", "CREATE_SESSION", INFO, msg);

        if(msg)
        {
            APIFree(msg);
        }
    }

    LOGGER_EXIT_DBG();
}

void NotifyLiveUpdateSession(_in_ LiveSessionInfo* liveInfo)
{
    USHORT serviceNameLength = MAX_DVB_TITLE;
    UBYTE serviceName[MAX_DVB_TITLE + 1] = {0};
    char* msg = NULL;

    LOGGER_ENTRY_DBG();

    if ((NULL != liveInfo) && (NULL != liveInfo->event_ref) && (NULL != liveInfo->serv_loc))
    {
        const DVB_EVENT_REF *event_ref = liveInfo->event_ref;
        ULONG genre = 0;

        if (NULL != liveInfo->service_genre && liveInfo->service_genre->genre_list_size > 0)
        {
            genre = liveInfo->service_genre->genre_list[0];
        }

        msg = APIMalloc(SESSION_UPDATE_LOG_LEN);

        if (msg)
        {
            memset_s(msg, SESSION_UPDATE_LOG_LEN, 0x00, SESSION_UPDATE_LOG_LEN);

            if (OK == ENGAPIDvbSimGetServiceName(liveInfo->serv_loc, serviceName, &serviceNameLength))
            {
                snprintf(msg, SESSION_UPDATE_LOG_LEN - 1, "#contentType=LIVE#contentTitle=%s#eventId=dvb://%x.%x.%x.%x#serviceId=dvb://%x.%x.%x#genre=%lu#channelName=%s",
                        liveInfo->content_title,
                        event_ref->original_network_id, event_ref->transport_stream_id, event_ref->service_id, event_ref->event_id,
                        event_ref->original_network_id, event_ref->transport_stream_id, event_ref->service_id,
                        genre, serviceName);
            }
            else
            {
                snprintf(msg, SESSION_UPDATE_LOG_LEN - 1, "#contentType=LIVE#contentTitle=%s#eventId=dvb://%x.%x.%x.%x#serviceId=dvb://%x.%x.%x#genre=%lu",
                        liveInfo->content_title,
                        event_ref->original_network_id, event_ref->transport_stream_id, event_ref->service_id, event_ref->event_id,
                        event_ref->original_network_id, event_ref->transport_stream_id, event_ref->service_id,
                        genre);
            }

            NotifyLoggingEvent("MEDIA_PLAYBACK", "UPDATE_SESSION", INFO, msg);
            APIFree(msg);
        }
    }

    LOGGER_EXIT_DBG();
}

void NotifyPlaybackFailureReason(_in_ const char *failureReason)
{
    LOGGER_ENTRY_DBG();
    char msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};
    bool isFatal = TRUE;
    if(NULL != failureReason)
    {
        snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                         "#contentType=%s#error=%s#isFatal=%d",
                         sessionInfo[CURRENT].contentType, failureReason, isFatal);
        NotifyLoggingEvent("MEDIA_PLAYBACK", "ERROR", INFO, msg);
    }
    LOGGER_EXIT_DBG();
}

/****************....ADBREAK EVENT related logging BEGIN....****************/

/*
 * ExtractUrlParameter: Helper function to extract parameter value from URL
 * 
 * @param url: URL string to parse
 * @param urlLength: Length of the URL string
 * @param paramName: Parameter name to search for (e.g., "adId=")
 * @param output: Buffer to store the extracted value
 * @param outputSize: Size of the output buffer
 * @return: OK on success, ERROR on failure
 */
static STATUS ExtractUrlParameter(const char* url,
                                  size_t urlLength,
                                  const char* paramName,
                                  char* output,
                                  size_t outputSize)
{
    char* paramStart = NULL;
    size_t paramNameLen = 0;
    size_t valueLen = 0;
    const char* valueStart = NULL;
    const char* valueEnd = NULL;
    errno_t status = EOK;

    /* Validate input parameters */
    if (url == NULL || paramName == NULL || output == NULL || outputSize == 0)
    {
        LOGGER_ERROR_DBG(("Invalid input parameters: url=%p, paramName=%p, output=%p, outputSize=%zu",
                         url, paramName, output, outputSize));
        return ERROR;
    }

    /* Initialize output buffer */
    memset_s(output, outputSize, 0, outputSize);

    /* Get parameter name length */
    paramNameLen = strnlen_s(paramName, MAX_URL_PARAM_NAME_LENGTH);
    if (paramNameLen == 0 || paramNameLen >= MAX_URL_PARAM_NAME_LENGTH)
    {
        LOGGER_ERROR_DBG(("Invalid parameter name length: %zu", paramNameLen));
        return ERROR;
    }

    /* Find parameter in URL using strstr_s */
    status = strstr_s((char*)url, urlLength, paramName, paramNameLen, &paramStart);
    if (status != EOK || paramStart == NULL)
    {
        LOGGER_ERROR_DBG(("Parameter '%s' not found in URL", paramName));
        return ERROR;
    }

    /* Move to the start of the value (after paramName) */
    valueStart = paramStart + paramNameLen;

    /* Find the end of the value (next '&' or end of string) */
    valueEnd = valueStart;
    while (valueEnd < (url + urlLength) && *valueEnd != '\0' && *valueEnd != '&')
    {
        valueEnd++;
    }

    /* Calculate value length */
    valueLen = valueEnd - valueStart;
    if (valueLen == 0 || valueLen >= outputSize)
    {
        LOGGER_ERROR_DBG(("Invalid value length: %zu (outputSize=%zu)", valueLen, outputSize));
        return ERROR;
    }

    /* Copy the value to output buffer */
    status = strncpy_s(output, outputSize, valueStart, valueLen);
    if (ERR_IS_NOTOK(status))
    {
        LOGGER_ERROR_DBG(("strncpy_s failed with status: %d", status));
        return ERROR;
    }

    /* Ensure null termination */
    output[valueLen] = '\0';

    return OK;
}

static STATUS GetAdList(MEDIAPLAYER_SESSION_HANDLE sessionHandle,
                        MEDIAPLAYER_AD_LIST *ad_list)
{
    USHORT ad_count = 0;
    STATUS status = ERROR;
    unsigned int ad_index = 0;

    do
    {
        status = ENGAPIMEDIAPLAYERGetAdListCount(sessionHandle, &ad_count);
        if (OK != status)
        {
            LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetAdListCount failed! " \
                             "Unable to get ad count"));
            ad_list->ad_count = 0;
            break;
        }

        LOGGER_DBG(("Ad count retrieved: %u", ad_count));

        if (ad_count == 0)
        {
            LOGGER_DBG(("No ads available in the content"));
            ad_list->ad_info = NULL;
            status = OK;
            break;
        }

        ad_list->ad_info = (MEDIAPLAYER_AD_INFO *)APIMalloc(
                               ad_count * sizeof(MEDIAPLAYER_AD_INFO));
        if (ad_list->ad_info == NULL)
        {
            LOGGER_ERROR_DBG(("APIMalloc failed for ad_info"));
            break;
        }
        memset_s(ad_list->ad_info, ad_count * sizeof(MEDIAPLAYER_AD_INFO),
                 0, ad_count * sizeof(MEDIAPLAYER_AD_INFO));

        ad_list->ad_count = ad_count;

        status = ENGAPIMEDIAPLAYERGetAdList(sessionHandle, ad_list);
        if (OK != status)
        {
            LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetAdList failed"));
            APIFree(ad_list->ad_info);
            ad_list->ad_info = NULL;
            ad_list->ad_count = 0;
            break;
        }

        LOGGER_DBG(("Ad list retrieved successfully - ad_count[%u], content start[%lu], content end[%lu]",
                ad_list->ad_count, ad_list->content_info.start_position,
                ad_list->content_info.end_position));

        /* Log individual ad information */
        for (ad_index = 0; ad_index < ad_list->ad_count; ad_index++)
        {
            LOGGER_DBG(("Ad[%u]: start_position[%lu], end_position[%lu], iframe_count[%u]",
                        ad_index, ad_list->ad_info[ad_index].start_position,
                        ad_list->ad_info[ad_index].end_position,
                        ad_list->ad_info[ad_index].iframe_count));
        }
    } while (false);

    return status;
}

/*
 * PreRollAdPresent: Check if pre-roll ad is present in the ad list
 *
 * @param ad_list: Pointer to MEDIAPLAYER_AD_LIST structure
 * @return: TRUE if pre-roll ad is present (start_position == 0), FALSE otherwise
 */
static BOOLEAN PreRollAdPresent(MEDIAPLAYER_AD_LIST *ad_list)
{
    unsigned int ad_index = 0;

    for (ad_index = 0; ad_index < ad_list->ad_count; ad_index++)
    {
        if (ad_list->ad_info[ad_index].start_position == 0)
        {
            LOGGER_DBG(("PreRollAdPresent: Pre-roll ad found at index %u", ad_index));
            return TRUE;
        }
    }

    LOGGER_DBG(("PreRollAdPresent: No pre-roll ad found"));
    return FALSE;
}

void NotifyAdBreakStartEvent(const PLAYER_AD_EVENT_INFO* adEventInfo,
                             unsigned char* adMessage,
                             uint32_t adMessageLength,
                             const PLAYER_CONTENT_EVENT_INFO* contentInfo)
{
    LOGGER_ENTRY_DBG();

    char msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};
    const char* adPosition = AD_POSITION_MID_ROLL;
    const char* assetName = "Astro_Ad";
    unsigned long long adBreakEndPosition = 0;
    unsigned long long contentStartPosition = 0;
    const char* adId = "";
    char extractedAdId[MAX_AD_ID_LENGTH] = {0};
    char extractedAdPosition[MAX_AD_POSITION_LENGTH] = {0};
    char extractedAssetName[MAX_AD_ASSET_NAME_LENGTH] = {0};
    char extractedAdDuration[MAX_AD_DURATION_STRING_LENGTH] = {0};
    unsigned long long adDuration = 0;
    STATUS extractionResult = ERROR;
    const char* streamUrl = "";
    const char* contentType = "";
    int adPosIndicator = 0;

    /* Validate input parameters */
    if (adEventInfo == NULL || contentInfo == NULL)
    {
        LOGGER_ERROR_DBG(("Invalid parameters: adEventInfo or contentInfo is NULL"));
        LOGGER_EXIT_DBG();
        return;
    }

    /* Extract values from structs */
    adBreakEndPosition = adEventInfo->endPosition;
    contentStartPosition = contentInfo->startPosition;

    /* Get streamUrl and contentType from sessionInfo[CURRENT] */
    if (strnlen_s((char*)sessionInfo[CURRENT].url, MEDIAPLAYER_MAX_URL_LENGTH) > 0)
    {
        streamUrl = (const char*)sessionInfo[CURRENT].url;
    }
    else
    {
        LOGGER_ERROR_DBG(("streamUrl is empty in sessionInfo[CURRENT]"));
    }

    if (strnlen_s((char*)sessionInfo[CURRENT].contentType, CONTENT_TYPE_LENGTH) > 0)
    {
        contentType = (const char*)sessionInfo[CURRENT].contentType;
    }
    else
    {
        LOGGER_ERROR_DBG(("contentType is empty in sessionInfo[CURRENT]"));
    }

    /* Try to extract ad parameters from URL in message field */
    if (adMessage != NULL && adMessageLength > 0)
    {
        LOGGER_DBG(("Attempting to extract ad parameters from URL message"));

        /* Extract adId from URL */
        extractionResult = ExtractUrlParameter((const char*)adMessage,
                                              adMessageLength,
                                              "adId=",
                                              extractedAdId,
                                              sizeof(extractedAdId));
        if (extractionResult == OK && strnlen_s(extractedAdId, sizeof(extractedAdId)) > 0)
        {
            adId = extractedAdId;
            LOGGER_DBG(("Extracted adId from URL: %s", adId));
        }
        else if (adEventInfo->id != NULL && adEventInfo->idLength > 0)
        {
            /* Fallback to id field if URL extraction failed */
            LOGGER_ERROR_DBG(("Failed to extract adId from URL, using fallback from id field"));
            adId = (const char*)adEventInfo->id;
            LOGGER_DBG(("Using adId from id field: %s", adId));
        }
        else
        {
            LOGGER_ERROR_DBG(("Failed to extract adId from URL and no fallback id available, using empty string"));
        }

        /* Extract adPosition from URL (was adType in URL parameter name) */
        extractionResult = ExtractUrlParameter((const char*)adMessage,
                                              adMessageLength,
                                              "adType=",
                                              extractedAdPosition,
                                              sizeof(extractedAdPosition));
        if (extractionResult == OK && strnlen_s(extractedAdPosition, sizeof(extractedAdPosition)) > 0)
        {
            /* Map adType URL parameter to proper-cased display string */
            if (ERR_IS_OK(strncasecmp_s(extractedAdPosition,
                                        sizeof(extractedAdPosition),
                                        AD_POSITION_PRE_ROLL, AD_POSITION_PRE_ROLL_LEN,
                                        &adPosIndicator)) &&
                (adPosIndicator == 0))
            {
                adPosition = AD_POSITION_PRE_ROLL;
            }
            else if (ERR_IS_OK(strncasecmp_s(extractedAdPosition,
                                             sizeof(extractedAdPosition),
                                             AD_POSITION_MID_ROLL, AD_POSITION_MID_ROLL_LEN,
                                             &adPosIndicator)) &&
                     (adPosIndicator == 0))
            {
                adPosition = AD_POSITION_MID_ROLL;
            }
            else if (ERR_IS_OK(strncasecmp_s(extractedAdPosition,
                                             sizeof(extractedAdPosition),
                                             AD_POSITION_POST_ROLL, AD_POSITION_POST_ROLL_LEN,
                                             &adPosIndicator)) &&
                     (adPosIndicator == 0))
            {
                adPosition = AD_POSITION_POST_ROLL;
            }
            else
            {
                adPosition = extractedAdPosition;
            }
            LOGGER_DBG(("Extracted adPosition from URL: %s", adPosition));
        }
        else
        {
            LOGGER_ERROR_DBG(("Failed to extract adPosition from URL, will use fallback calculation"));
        }

        /* Extract assetName from adTitle in URL */
        extractionResult = ExtractUrlParameter((const char*)adMessage,
                                              adMessageLength,
                                              "adTitle=",
                                              extractedAssetName,
                                              sizeof(extractedAssetName));
        if (extractionResult == OK && strnlen_s(extractedAssetName, sizeof(extractedAssetName)) > 0)
        {
            assetName = extractedAssetName;
            LOGGER_DBG(("Extracted assetName from URL adTitle: %s", assetName));
        }
        else
        {
            /* Fallback to "Astro_Ad" if adTitle not found */
            LOGGER_ERROR_DBG(("Failed to extract assetName from URL adTitle, using fallback: Astro_Ad"));
            assetName = "Astro_Ad";
            LOGGER_DBG(("adTitle not found in URL, using fallback assetName: %s", assetName));
        }

        /* Extract adDuration from URL if available */
        extractionResult = ExtractUrlParameter((const char*)adMessage,
                                              adMessageLength,
                                              "adDuration=",
                                              extractedAdDuration,
                                              sizeof(extractedAdDuration));
        if (strnlen_s(extractedAdDuration, sizeof(extractedAdDuration)) > 0)
        {
            /* Convert extracted string to number */
            adDuration = strtoull(extractedAdDuration, NULL, 10);
            LOGGER_DBG(("Extracted adDuration from URL: %llu", adDuration));
        }
        else
        {
            LOGGER_ERROR_DBG(("Failed to extract adDuration from URL, will calculate from positions"));
        }
    }
    else if (adEventInfo->id != NULL && adEventInfo->idLength > 0)
    {
        /* Fallback to id field if message is not available */
        LOGGER_ERROR_DBG(("adMessage not available, using fallback adId from id field"));
        adId = (const char*)adEventInfo->id;
        LOGGER_DBG(("No URL message available, using adId from id field: %s", adId));
    }
    else
    {
        LOGGER_ERROR_DBG(("No adMessage and no id field available for adId"));
    }

    /* Fallback ad position calculation (only pre-roll or mid-roll)
     * This is used if URL extraction did not provide adPosition
     */
    if (strnlen_s(extractedAdPosition, sizeof(extractedAdPosition)) == 0)
    {
        if (contentStartPosition > 0 && adBreakEndPosition <= contentStartPosition)
        {
            /* Ad ends at or before content starts - this is pre-roll */
            adPosition = AD_POSITION_PRE_ROLL;
        }
        else
        {
            /* Default to mid-roll for all other cases */
            adPosition = AD_POSITION_MID_ROLL;
        }
    }

    /* Calculate adDuration if not extracted from URL */
    if (adDuration == 0 && adEventInfo->endPosition >= adEventInfo->startPosition)
    {
        adDuration = adEventInfo->endPosition - adEventInfo->startPosition;
        LOGGER_DBG(("Calculated adDuration from positions (ms): %llu", adDuration));
         /* Convert adDuration from milliseconds to seconds */
        if (adDuration > 0)
        {
            adDuration = adDuration / MILLISECONDS_PER_SECOND;
            LOGGER_DBG(("Converted adDuration to seconds: %llu", adDuration));
        }
    }
    else if (adDuration == 0)
    {
        LOGGER_ERROR_DBG(("Cannot calculate adDuration: endPosition=%llu < startPosition=%llu",
                         adEventInfo->endPosition, adEventInfo->startPosition));
    }

    /* Log ad break parameters for debugging */
    LOGGER_DBG(("NotifyAdBreakStartEvent: contentType=[%s]", contentType));
    LOGGER_DBG(("NotifyAdBreakStartEvent: assetName=[%s]", assetName));
    LOGGER_DBG(("NotifyAdBreakStartEvent: adId=[%s]", adId));
    LOGGER_DBG(("NotifyAdBreakStartEvent: adPosition=[%s]", adPosition));
    LOGGER_DBG(("NotifyAdBreakStartEvent: adDuration(seconds)=[%llu]", adDuration));
    LOGGER_DBG(("NotifyAdBreakStartEvent: streamUrl=[%s]", streamUrl));

    snprintf((char*)msg, MEDIAPLAYER_MAX_BLOB_LENGTH, "%s%s%s%s%s%s%s%s%s%s%s%llu",
                    "#contentType=", contentType,
                    "#assetName=", assetName,
                    "#streamUrl=", streamUrl,
                    "#adId=", adId,
                    "#adPosition=", adPosition,
                    "#adDuration=", adDuration);

    NotifyLoggingEvent("MEDIA_PLAYBACK", "ADBREAK_START", INFO, msg);

    LOGGER_EXIT_DBG();
}

void NotifyAdBreakEndEvent(BOOLEAN isAdBreakSessionEnded)
{
    LOGGER_ENTRY_DBG();

    char msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};
    const char* contentType = "";

    /* Get contentType from sessionInfo[CURRENT] */
    if (strnlen_s((char*)sessionInfo[CURRENT].contentType, CONTENT_TYPE_LENGTH) > 0)
    {
        contentType = (const char*)sessionInfo[CURRENT].contentType;
    }

    /* Include session end flag and content type in the message */
    snprintf(msg, sizeof(msg), "#adBreakSessionEnded=%s#contentType=%s",
             isAdBreakSessionEnded ? "true" : "false", contentType);

    /* Notify the ad break end event with session end flag */
    NotifyLoggingEvent("MEDIA_PLAYBACK", "ADBREAK_END", INFO, msg);

    LOGGER_EXIT_DBG();
}
/****************....ADBREAK EVENT related logging END....****************/

static void UpdateStateChange(MEDIAPLAYER_NOTIFY_PAYLOAD payload,
                         UBYTE* contentType, UBYTE* contentId)
{
    LOGGER_ENTRY_DBG();
    MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA state =
                                        payload.event_payload.state_change_data;

    MEDIAPLAYER_SESSION_HANDLE sessionHandle = payload.session_handle;
    char msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};
    UBYTE serviceInfo[MAX_TRIPLET_SIZE] = {0};
    UBYTE contentIdInfoMsg[CONTENT_ID_INFO_MSG_LENGTH] = {0};
    UBYTE sessionIdInfoMsg[LOGGER_SESSION_ID_LENGTH] = {0};
    char recordTimeInfoMsg[MAX_RECORD_TIME_INFO_MSG_LENGTH] = {0};
    UBYTE recordingPlaybackStartTime[UTC_DATE_FORMAT_LENGTH] = {0};
    UBYTE recordingPlaybackSessionId[LOGGER_SESSION_ID_LENGTH] = {0};
    char type[PLAYBACK_EVENT_LENGTH] = {0};
    char audioFormatInfo[AUDIO_COMPONENT_TYPE_LENGTH] = {0};
    static char langInfo[LANG_LOG_LENGTH] = {0};
    static char subLangInfo[LANG_LOG_LENGTH] = {0};
    UBYTE deviceId[CA_STB_MAX_DATA_LENGTH] = {0};
    BOOLEAN eventNeedsToBeLogged = FALSE; // else empty string would be logged.
    LONG position = 0;
    int diff = 0;
    size_t sizeN = 0;
    BOOLEAN vodPlayback = FALSE; // to determine whether serviceInfo must be logged.
    char errorStr[MEDIAPLAYER_ERROR_STRING_INFO_MSG_LENGTH] = {0};
    char errorStrEx[MEDIAPLAYER_ERROR_STRING_INFO_MSG_LENGTH] = {0};
    LONG speed = 1000;
    char speedInfo[SPEED_INFO_LOG_LEN] = {0};
    char *msgEx = NULL;
    STREAMING_SESSION_INFO recordingSessionInfo = {0};
    MEDIAPLAYER_STATE_PLAY_START_DATA playStartData = {0};
    MEDIAPLAYER_STATE_PLAY_STOP_DATA playStopData = {0};
    MEDIAPLAYER_STATE_PLAY_PAUSE_DATA playPauseData = {0};
    unsigned long long adDuration = 0;
    const char *adPosition = NULL;
    const char *adId = NULL;
    MEDIAPLAYER_AD_LIST ad_list = {0};
    const char *contentType_str = NULL;
    const char *streamUrl_str = NULL;

    msgEx = APIMalloc(MEDIAPLAYER_MAX_BLOB_LENGTH);
    if(!msgEx)
    {
        LOGGER_ERROR_DBG(("Allocation Failed for msgEx"));
        return;
    }
    memset_s(msgEx, MEDIAPLAYER_MAX_BLOB_LENGTH, 0, MEDIAPLAYER_MAX_BLOB_LENGTH);

    sizeN = strnlen_s((const char*)contentType, CONTENT_TYPE_LENGTH);
    if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                            "VOD", sizeN, &diff)) && (!diff))
    {
        vodPlayback = TRUE;
    }

    RetrieveDVBTripletAndContentId(contentType, contentId,
                                   serviceInfo, contentIdInfoMsg);

    RetrieveSessionInfo(contentId, contentType, sessionIdInfoMsg);

    LOGGER_DBG(("play_state[%d]", state.play_state));

    switch (state.play_state)
    {
        case MEDIAPLAYER_STATE_PLAY_STARTING:
            LOGGER_DBG(("STATE::MEDIAPLAYER_STATE_PLAY_STARTING"));
            break;

        case MEDIAPLAYER_STATE_PLAY_STARTED:
            LOGGER_DBG(("STATE::MEDIAPLAYER_STATE_PLAY_STARTED"));

            eventNeedsToBeLogged = TRUE;
            playEventHandled = TRUE;

            // in case of recording, get the triplet.
            if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                                     "RECORDING", sizeN, &diff)) && (!diff))
            {
                SetRecordTimeInfoMsg(contentId, recordTimeInfoMsg);

                // for local RECORDING playback,
                // sessionId should be <deviceId>-<serviceTriplet>-<currentTime>
                if (VWSS_API_STATUS_OK != VWSS_UTIL_GetDeviceId(deviceId))
                {
                    LOGGER_DBG(("VWSS_UTIL_GetDeviceId Failed to get deviceID"));
                }

                EpochTimeConverter((char*) recordingPlaybackStartTime, time(NULL));

                snprintf((char*) recordingPlaybackSessionId,
                          LOGGER_SESSION_ID_LENGTH,
                          "%s-%s-%s",
                          deviceId, serviceInfo, recordingPlaybackStartTime);
                recordingSessionInfo.session_id = recordingPlaybackSessionId;
                recordingSessionInfo.content_type = "RECORDING";
                recordingSessionInfo.content_id = serviceInfo;
                recordingSessionInfo.url = contentId;

                NotifyStreamingSessionObjectChange(&recordingSessionInfo);
                /* TODO(rajatpai): refactor this code to reduce no. of calls to
                 * RetrieveSessionId.
                 * Currently, retrieve sessionId once more as sessionId has
                 * now been freshly created.
                 */
                RetrieveSessionInfo(contentId, contentType, sessionIdInfoMsg);
                LOGGER_DBG(("sessionId for %s playback is [%s]",
                                 contentType, recordingPlaybackSessionId));
            }

            if (OK != ENGAPIMEDIAPLAYERGetPosition(sessionHandle, &position))
            {
                 LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetPosition failed! " \
                 "Position will not be proper position[%d]", position));
                 position = 0;
            }
            position = position/1000;

            if (!vodPlayback)
            {
                LOGGER_DBG(("Reporting PLAY event!"));
                sizeN = strnlen_s("PLAY", PLAYBACK_EVENT_LENGTH);
                strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "PLAY", sizeN);
            }
            else // Meant especially for Conviva. For IVP-A, this event is ignored.
            {
                LOGGER_DBG(("Updating Conviva session..."));
                sizeN = strnlen_s("UPDATE_CONVIVA_SESSION", PLAYBACK_EVENT_LENGTH);
                strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH,
                          "UPDATE_CONVIVA_SESSION", sizeN);
            }

            /* Get default audio and subtitle languages for current asset. */
            RetrieveActiveAudioAndSubtitleLangInfo(payload, audioFormatInfo,
                                           langInfo, subLangInfo);

            LOGGER_DBG(("PLAY:: contentType[%s], contentId[%s], " \
                        "position[%d] recordTimeInfoMsg[%s]",
                        contentType, contentId, position, recordTimeInfoMsg));
            snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                    "%s%s%s%s%s%s%ld%s%s%s%s",
                    "#contentType=", contentType,
                    (!vodPlayback ? "#serviceId=" : ""), serviceInfo,
                    contentIdInfoMsg, "#position=", position,
                    recordTimeInfoMsg, audioFormatInfo, langInfo,
                    subLangInfo);

            sizeN = strnlen_s((char*)contentType, CONTENT_TYPE_LENGTH);
            if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                                     "RECORDING", sizeN, &diff)) && (!diff))
            {
                strncat_s((char*)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                          "#sessionStatus=SUCCESS", SESSION_STATUS_INFO_LENGTH);
            }
            break;

        case MEDIAPLAYER_STATE_PLAY_STOPPED:
            LOGGER_DBG(("STATE:: MEDIAPLAYER_STATE_PLAY_STOPPED"));
            playStopData = state.extra_info.play_stop_data;
            NotifyStopEx(&playStopData);
            break;

        case MEDIAPLAYER_STATE_PLAY_STOPPING:
            LOGGER_DBG(("STATE::MEDIAPLAYER_STATE_PLAY_STOPPING"));
            break;

        case MEDIAPLAYER_STATE_BUFFERING:
            eventNeedsToBeLogged = TRUE;
            if ((ENGAPIMEDIAPLAYERGetSpeed(sessionHandle, &speed)) == ERROR)
            {
                LOGGER_DBG(("ENGAPIMEDIAPLAYERGetSpeed:: failed!"));
            }
            snprintf(speedInfo, 5, "%s%d",
                               (speed < 0 ? "-X" : "X"), abs(speed/1000));

            if (OK != ENGAPIMEDIAPLAYERGetPosition(sessionHandle, &position))
            {
                 LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetPosition failed! " \
                 "Position will not be proper position[%d]", position));
                 position = 0;
            }
            position = position/1000;
            /* Get default audio and subtitle languages for current asset. */
            RetrieveActiveAudioAndSubtitleLangInfo(payload, audioFormatInfo,
                                             langInfo, subLangInfo);

            LOGGER_DBG(("STATE:: MEDIAPLAYER_STATE_BUFFERING contentType[%s]," \
                        " contentId[%s] position[%d]",
                        contentType, contentId, position));
            snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                                "%s%s%s%s%s%s%s%s%ld%s%s", "#contentType=",
                                contentType, (!vodPlayback ? "#serviceId=" : ""),
                                serviceInfo, contentIdInfoMsg, "#speed=", speedInfo,
                                "#position=", position, langInfo, subLangInfo);

            /* IPDTH-14461: Reporting "Buffer Start" & Buffer Endï¿½ event to IVP-A
               Setting "BUFFERING_START" event type for MEDIAPLAYER_STATE_BUFFERING */
            sizeN = strnlen_s("BUFFERING_START", PLAYBACK_EVENT_LENGTH);
            strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "BUFFERING_START", sizeN);
            break;

        case MEDIAPLAYER_STATE_PAUSE:
            isPaused = TRUE;
            eventNeedsToBeLogged = TRUE;
            if(OK != ENGAPIMEDIAPLAYERGetPosition(sessionHandle, &position))
            {
                 LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetPosition failed! " \
                 "Position will not be proper position[%d]", position));
                 position = 0;
            }
            position = position/1000;
            f_skipStartPosition = position;
            LOGGER_DBG(("STATE:: MEDIAPLAYER_STATE_PAUSE contentType[%s], " \
                        "contentId[%s], position[%d]",
                        contentType, contentId, position));
            snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                              "%s%s%s%s%s%s%ld",
                              "#contentType=", contentType,
                              (!vodPlayback ? "#serviceId=" : ""), serviceInfo,
                              contentIdInfoMsg,
                              "#position=", position);

            sizeN = strnlen_s("PAUSE", PLAYBACK_EVENT_LENGTH);
            strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "PAUSE", sizeN);
            if(vodPlayback)
            {
                playPauseData = state.extra_info.play_pause_data;
                LOGGER_DBG(("STATE:: MEDIAPLAYER_STATE_PLAY_PAUSE_DATA bitRate[%lu] playTime[%u] playbackBandwidth[%u]",
                            playPauseData.bitrate, playPauseData.play_time, playPauseData.playback_bandwidth));
                snprintf((char *)msgEx, MEDIAPLAYER_MAX_BLOB_LENGTH,
                                "%s%lu%s%u%s%u%s",
                                "#bitRate=", playPauseData.bitrate,
                                "#playTime=", playPauseData.play_time,
                                "#playbackBandwidth=", playPauseData.playback_bandwidth,
                                contentIdInfoMsg);
                // Sending extended event immediately.
                NotifyLoggingEvent("MEDIA_PLAYBACK", "PAUSE_EX", INFO, msgEx);
            }
            break;

        case MEDIAPLAYER_STATE_ERROR:
            LOGGER_DBG(("STATE:: MEDIAPLAYER_STATE_ERROR Reason for failure [%d]",
                                 state.failure_reason_data.failure_reason));

            if (OK != ENGAPIMEDIAPLAYERGetPosition(sessionHandle, &position))
            {
                 LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetPosition failed! " \
                 "Position will not be proper position[%d]", position));
                 position = 0;
            }
            position = position/1000;
            LOGGER_DBG(("ERROR:: contentType[%s], contentId[%s], " \
                        "position[%d] recordTimeInfoMsg[%s]",
                        contentType, contentId, position, recordTimeInfoMsg));

            CreateErrorString(state.failure_reason_data, errorStr, errorStrEx);
            LOGGER_DBG(("errorStr[%s] errorStrEx[%s]", errorStr, errorStrEx));

            snprintf((char *)msgEx, MEDIAPLAYER_MAX_BLOB_LENGTH,
                         "%s%s", errorStrEx, contentIdInfoMsg);
            // Sending extended event immediately.
            NotifyLoggingEvent("MEDIA_PLAYBACK", "ERROR_EX", INFO, msgEx);

            snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                         "%s%s%s%s%s%s%s%s%s%s%ld",
                         "#contentType=", contentType,
                         (!vodPlayback ? "#serviceId=" : ""), serviceInfo,
                         contentIdInfoMsg, errorStr, langInfo, subLangInfo,
                         "#sessionStatus=FAILURE", "#position=", position);
            sizeN = strnlen_s("ERROR", PLAYBACK_EVENT_LENGTH);
            strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "ERROR", sizeN);
            eventNeedsToBeLogged = TRUE;
            break;

        case MEDIAPLAYER_STATE_VIDEO_COMPONENT_STARTED:
        case MEDIAPLAYER_STATE_HAS_ENOUGH_DATA:
            // Retrieve playback speed. Ignore this event if speed is != 1000.
            if ((ENGAPIMEDIAPLAYERGetSpeed(sessionHandle, &speed)) == ERROR)
            {
                LOGGER_DBG(("ENGAPIMEDIAPLAYERGetSpeed:: failed!"));
            }
            snprintf(speedInfo, 5, "%s%d",
                               (speed < 0 ? "-X" : "X"), abs(speed/1000));

            eventNeedsToBeLogged = TRUE;
            playEventHandled = TRUE;
            LOGGER_DBG(("STATE::MEDIAPLAYER_STATE_VIDEO_COMPONENT_STARTED or" \
                              " MEDIAPLAYER_STATE_HAS_ENOUGH_DATA"));
            if (OK != ENGAPIMEDIAPLAYERGetPosition(sessionHandle, &position))
            {
                 LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetPosition failed! " \
                 "Position will not be proper position[%d]", position));
                 position = 0;
            }
            position = position/1000;
            LOGGER_DBG((" position[%d]", position));

            /* IPDTH-14461: Reporting "Buffer Start" & Buffer Endï¿½ event to IVP-A
               Setting BUFFERING_END event type for MEDIAPLAYER_STATE_HAS_ENOUGH_DATA */
            if (state.play_state == MEDIAPLAYER_STATE_HAS_ENOUGH_DATA)
            {
                sizeN = strnlen_s("BUFFERING_END", PLAYBACK_EVENT_LENGTH);
                strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "BUFFERING_END", sizeN);
            }
            else
            {
                sizeN = strnlen_s("PLAY", PLAYBACK_EVENT_LENGTH);
                strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "PLAY", sizeN);
            }

            /* Get default audio and subtitle languages for current asset. */
            RetrieveActiveAudioAndSubtitleLangInfo(payload, audioFormatInfo,
                                             langInfo, subLangInfo);

            LOGGER_DBG(("PLAY:: contentType[%s], contentId[%s]",
                        contentType, contentId));
            snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                    "%s%s%s%s%s%s%ld%s%s%s%s",
                    "#contentType=", contentType,
                    (!vodPlayback ? "#serviceId=" : ""), serviceInfo,
                    contentIdInfoMsg, "#position=", position,
                    langInfo, subLangInfo, "#speed=", speedInfo);

            break;

        case MEDIAPLAYER_STATE_VIDEO_COMPONENT_PRESENTED:
            isVideoPresented = TRUE;
            if(vodPlayback)
            {
                eventNeedsToBeLogged = TRUE;
                playStartData = state.extra_info.play_start_data;
                LOGGER_DBG(("STATE:: MEDIAPLAYER_STATE_VIDEO_COMPONENT_PRESENTED " \
                           "bitRate[%lu], clickToPlay[%u], playbackBandwidth[%u]" \
                           "contentIdInfoMsg[%s]",
                            playStartData.bitrate,
                            playStartData.click_to_play,
                            playStartData.playback_bandwidth,
                            contentIdInfoMsg));
                snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                            "%s%lu%s%u%s%u%s",
                            "#bitRate=", playStartData.bitrate,
                            "#clickToPlay=", playStartData.click_to_play,
                            "#playbackBandwidth=", playStartData.playback_bandwidth,
                            contentIdInfoMsg);

                sizeN = strnlen_s("PLAY_START_EX", PLAYBACK_EVENT_LENGTH);
                strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "PLAY_START_EX", sizeN);
            }
            break;
        case MEDIAPLAYER_STATE_ABR_ASSET_INFO:
        {
            contentType_str = (const char *)contentType;
            streamUrl_str = (const char *)sessionInfo[CURRENT].url;

            LOGGER_DBG(("STATE::MEDIAPLAYER_STATE_ABR_ASSET_INFO"));

            if (OK == GetAdList(sessionHandle, &ad_list))
            {
                if (PreRollAdPresent(&ad_list))
                {
                    LOGGER_DBG(("Pre-roll ads present, sending ADBREAK_START"));
                    adPosition = AD_POSITION_PRE_ROLL;
                    adId = "";

                    if (ad_list.ad_info != NULL && ad_list.ad_count > 0)
                    {
                        if (ad_list.ad_info[0].end_position >=
                            ad_list.ad_info[0].start_position)
                        {
                            adDuration = (ad_list.ad_info[0].end_position -
                                          ad_list.ad_info[0].start_position) /
                                         MILLISECONDS_PER_SECOND;
                        }
                    }

                    snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                             "%s%s%s%s%s%s%s%s%s%s%s%llu",
                             "#contentType=", contentType_str,
                             "#assetName=", "Astro_Ad",
                             "#streamUrl=", streamUrl_str,
                             "#adId=", adId,
                             "#adPosition=", adPosition,
                             "#adDuration=", adDuration);

                    NotifyLoggingEvent("MEDIA_PLAYBACK", "ADBREAK_START", INFO,
                                       msg);
                }
                else
                {
                    LOGGER_DBG(("No pre-roll ads, sending ATTACH_CONVIVA_SESSION"));
                    snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                             "%s%s%s",
                             "#contentType=", contentType_str,
                             (char *)sessionIdInfoMsg);
                    NotifyLoggingEvent("MEDIA_PLAYBACK", "ATTACH_CONVIVA_SESSION",
                                       INFO, msg);
                }
            }
            else
            {
                LOGGER_ERROR_DBG(("GetAdList failed"));
            }

            if (ad_list.ad_info != NULL)
            {
                APIFree(ad_list.ad_info);
                ad_list.ad_info = NULL;
                LOGGER_DBG(("Freed ad_list.ad_info memory"));
            }
        }
        break;
        default:
            LOGGER_DBG(("Unknown STATE"));
            break;
    }

    if ((type != NULL) && eventNeedsToBeLogged)
    {
        strncat_s((char*)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                  (char*)sessionIdInfoMsg, LOGGER_SESSION_ID_LENGTH);
        NotifyLoggingEvent("MEDIA_PLAYBACK", type, INFO, msg);
    }

    sizeN = strnlen_s((const char*)contentType, CONTENT_TYPE_LENGTH);
    if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                             "LIVE", sizeN, &diff)) && (!diff)
        && state.play_state == MEDIAPLAYER_STATE_PLAY_STARTED)
    {
        // Store serviceId and sessionId for the LIVE session for STOP event.
        sizeN = strnlen_s((const char*)serviceInfo, MAX_TRIPLET_SIZE);
        if (ERR_IS_NOTOK(
                strncpy_s((char*)liveSessionInfo.serviceInfo, MAX_TRIPLET_SIZE,
                          (char*)serviceInfo, sizeN)))
        {
            LOGGER_ERROR_DBG(("Strncpy of serviceInfo failed!"));
        }

        sizeN = strnlen_s((const char*)sessionIdInfoMsg,
                                                    LOGGER_SESSION_ID_LENGTH);
        if (ERR_IS_NOTOK(
                strncpy_s((char*)liveSessionInfo.sessionIdInfoMsg,
                    LOGGER_SESSION_ID_LENGTH, (char*)sessionIdInfoMsg, sizeN)))
        {
            LOGGER_ERROR_DBG(("Strncpy of sessionIdInfoMsg failed!"));
        }
    }

    if(msgEx)
    {
        APIFree(msgEx);
        msgEx = NULL;
    }

    LOGGER_EXIT_DBG();
}

static void UpdatePosition(MEDIAPLAYER_NOTIFY_PAYLOAD payload,
                                 UBYTE* contentType,
                                 UBYTE* contentId)
{
    LOGGER_ENTRY_DBG();

    MEDIAPLAYER_SESSION_HANDLE sessionHandle = payload.session_handle;
    UBYTE serviceInfo[MAX_TRIPLET_SIZE] = {0};
    UBYTE contentIdInfoMsg[CONTENT_ID_INFO_MSG_LENGTH] = {0};
    UBYTE sessionIdInfoMsg[LOGGER_SESSION_ID_LENGTH] = {0};
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA positionChangeDate =
                                     payload.event_payload.position_change_data;
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO positionChangeExtraData= {0};
    char audioFormatInfo[AUDIO_COMPONENT_TYPE_LENGTH] = {0};
    char langInfo[LANG_LOG_LENGTH] = {0};
    char subLangInfo[LANG_LOG_LENGTH] = {0};
    UBYTE playType[CONTENT_TYPE_LENGTH] = {0};
    int diff = 0;
    size_t sizeN = 0;
    char *msg = NULL;
    char *type = NULL;
    char *ivpaType = NULL; //For SKIP_FORWARD/SKIP_BACKWARD events for IVPA

    msg = APIMalloc(MEDIAPLAYER_MAX_BLOB_LENGTH);
    if(!msg)
    {
        LOGGER_ERROR_DBG(("Allocation Failed for msg "));
        return;
    }
    memset_s(msg, MEDIAPLAYER_MAX_BLOB_LENGTH, 0, MEDIAPLAYER_MAX_BLOB_LENGTH);

    type = APIMalloc(PLAYBACK_EVENT_LENGTH);
    ivpaType = APIMalloc(PLAYBACK_EVENT_LENGTH);
    if(!type || !ivpaType)
    {
        LOGGER_ERROR_DBG(("Allocation Failed for type/ivpaType "));
        if(msg)
        {
            APIFree(msg);
            msg = NULL;
        }

        if(type)
        {
            APIFree(type);
            type = NULL;
        }

        if(ivpaType)
        {
            APIFree(ivpaType);
            ivpaType = NULL;
        }

        return;
    }
    memset_s(type, PLAYBACK_EVENT_LENGTH, 0, PLAYBACK_EVENT_LENGTH);
    memset_s(ivpaType, PLAYBACK_EVENT_LENGTH, 0, PLAYBACK_EVENT_LENGTH);

    BOOLEAN vodPlayback = FALSE; // to determine whether serviceInfo must be logged.

    sizeN = strnlen_s((const char*)contentType, CONTENT_TYPE_LENGTH);
    if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                             "VOD", sizeN, &diff)) && (!diff))
    {
        vodPlayback = TRUE;
    }

    switch (positionChangeDate.position_offset)
    {
         /* Play position given since the beggining of file */
         case MEDIAPLAYER_POSITION_BOF:
            if(vodPlayback)
            {
                RetrieveDVBTripletAndContentId(contentType, contentId,
                                               serviceInfo, contentIdInfoMsg);

                positionChangeExtraData = positionChangeDate.position_chng_extra_info;

                LOGGER_DBG(("Offset: Position::MEDIAPLAYER_POSITION_BOF :: " \
                            "MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO " \
                            "change type [%d] bitRate[%lu] playbackBandwidth[%u]",
                            positionChangeDate.position_chng_type,
                            positionChangeExtraData.bitrate,
                            positionChangeExtraData.playback_bandwidth));

                snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                    "%s%lu%s%u%s",
                    "#bitRate=", positionChangeExtraData.bitrate,
                    "#playbackBandwidth=", positionChangeExtraData.playback_bandwidth,
                    contentIdInfoMsg);

                if(positionChangeDate.position_chng_type ==
                        MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE_FORWARD)
                {
                    LOGGER_DBG(("Position change type:: FORWARD"));
                    sizeN = strnlen_s("FORWARD_EX", PLAYBACK_EVENT_LENGTH);
                    strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "FORWARD_EX", sizeN);
                    sizeN = strnlen_s("SKIP_FORWARD", PLAYBACK_EVENT_LENGTH);
                    strncpy_s((char*)ivpaType, PLAYBACK_EVENT_LENGTH, "SKIP_FORWARD", sizeN);

                }
                else if(positionChangeDate.position_chng_type ==
                        MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE_REWIND)
                {
                    LOGGER_DBG(("Position change type:: REWIND"));
                    sizeN = strnlen_s("REWIND_EX", PLAYBACK_EVENT_LENGTH);
                    strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "REWIND_EX", sizeN);
                    sizeN = strnlen_s("SKIP_BACKWARD", PLAYBACK_EVENT_LENGTH);
                    strncpy_s((char*)ivpaType, PLAYBACK_EVENT_LENGTH, "SKIP_BACKWARD", sizeN);
                }
                else
                {
                    LOGGER_DBG(("Position change type:: INVALID!!!"));
                    if(msg)
                    {
                        APIFree(msg);
                        msg = NULL;
                    }

                    if(type)
                    {
                        APIFree(type);
                        type = NULL;
                    }

                    if(ivpaType)
                    {
                        APIFree(ivpaType);
                        ivpaType = NULL;
                    }
                    return;
                }

                NotifyLoggingEvent("MEDIA_PLAYBACK", type, INFO, msg);

                /* Get default audio and subtitle languages for current asset. */
                RetrieveActiveAudioAndSubtitleLangInfo(payload, audioFormatInfo,
                                                       langInfo, subLangInfo);
                RetrieveSessionInfo(contentId, playType, sessionIdInfoMsg);

                memset_s(msg, MEDIAPLAYER_MAX_BLOB_LENGTH, 0, MEDIAPLAYER_MAX_BLOB_LENGTH);
                snprintf((char*)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,"%s%s%s%s%s%s%s%s%d",
                       "#contentType=", playType,
                       (!vodPlayback ? "#serviceId=" : ""), (char*)serviceInfo,
                       (char*)contentIdInfoMsg, langInfo, sessionIdInfoMsg,
                       "#position=", f_skipStartPosition);
                NotifyLoggingEvent("MEDIA_PLAYBACK", ivpaType, INFO, msg);
            }
            break;

         /* Play position given from end of File */
         case MEDIAPLAYER_POSITION_EOF:
             RetrieveDVBTripletAndContentId(contentType, contentId,
                                            serviceInfo, contentIdInfoMsg);

             RetrieveSessionInfo(contentId, contentType, sessionIdInfoMsg);

             LOGGER_DBG(("Offset: Position::MEDIAPLAYER_POSITION_EOF"));

             snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH, "%s%s%s%s%s%s",
                                  "#contentType=", contentType,
                                  (!vodPlayback ? "#serviceId=" : ""), serviceInfo,
                                  contentIdInfoMsg, sessionIdInfoMsg);

             NotifyLoggingEvent("MEDIA_PLAYBACK", "EOF", INFO, msg);
             break;

         /* Play position given relative to the current play position */
         case MEDIAPLAYER_POSITION_CURRENT:
             LOGGER_DBG(("Offset: Position::MEDIAPLAYER_POSITION_CURRENT"));
             break;

          /* Play position given current playing event boundary is crossed
             while RB Playback. */
         case MEDIAPLAYER_POSITION_NEW_EVENT_REACHED:
             LOGGER_DBG(("Offset: Position::MEDIAPLAYER_POSITION_" \
                                    "NEW_EVENT_REACHED"));
             break;

         default:
             LOGGER_DBG(("Unknown Offset"));
             break;
    }

    if(msg)
    {
        APIFree(msg);
        msg = NULL;
    }

    if(type)
    {
        APIFree(type);
        type = NULL;
    }

    if(ivpaType)
    {
        APIFree(ivpaType);
        ivpaType = NULL;
    }

    LOGGER_EXIT_DBG();
}

static void UpdateSpeed(MEDIAPLAYER_NOTIFY_PAYLOAD payload,
                        UBYTE* contentType, UBYTE* contentId)
{
    LOGGER_ENTRY_DBG();

    char msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};
    UBYTE serviceInfo[MAX_TRIPLET_SIZE] = {0};
    UBYTE contentIdInfoMsg[CONTENT_ID_INFO_MSG_LENGTH] = {0};
    UBYTE sessionIdInfoMsg[LOGGER_SESSION_ID_LENGTH] = {0};
    char type[PLAYBACK_EVENT_LENGTH] = {0};
    LONG speed = payload.event_payload.speed_change_data.speed;
    char speedInfo[SPEED_INFO_LOG_LEN] = {0};
    LONG position = 0;
    int diff = 0;
    size_t sizeN = 0;
    BOOLEAN vodPlayback = FALSE; // to determine whether serviceInfo must be logged.

    sizeN = strnlen_s((const char*)contentType, CONTENT_TYPE_LENGTH);
    if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                             "VOD", sizeN, &diff)) && (!diff))
    {
        vodPlayback = TRUE;
    }

    RetrieveDVBTripletAndContentId(contentType, contentId,
                                   serviceInfo, contentIdInfoMsg);

    RetrieveSessionInfo(contentId, contentType, sessionIdInfoMsg);

    if(OK != ENGAPIMEDIAPLAYERGetPosition(payload.session_handle, &position))
    {
        LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetPosition failed! " \
                   "Position will not be proper position[%d]", position));
        position = 0;
    }

    position = position/1000;

    if(speed == 0)
    {
        LOGGER_DBG(("PAUSE speed[%d] contentType[%s]contentId[%s]position[%ld]",
                                    speed, contentType, contentId, position));

        snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH, "%s%s%s%s%s%s%ld%s",
                                "#contentType=", contentType,
                                (!vodPlayback ? "#serviceId=" : ""), serviceInfo,
                                contentIdInfoMsg,
                                "#position=", position, sessionIdInfoMsg);

        NotifyLoggingEvent("MEDIA_PLAYBACK", "PAUSE", INFO, msg);
        isPaused = TRUE;
        f_skipStartPosition = position;
    }
    else if(speed == 1000)
    {
        if (isPaused)
        {
            sizeN = strnlen_s("RESUME", PLAYBACK_EVENT_LENGTH);
            strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "RESUME", sizeN);
            isPaused = FALSE;
        }
        else
        {
            if (playEventHandled == TRUE)
            {
                LOGGER_DBG(("MEDIA_PLAYBACK PLAY event is logged already!" \
                                                               " Returning!"));
                playEventHandled = FALSE;
                return;
            }
            sizeN = strnlen_s("PLAY", PLAYBACK_EVENT_LENGTH);
            strncpy_s((char*)type, PLAYBACK_EVENT_LENGTH, "PLAY", sizeN);
        }

        LOGGER_DBG(("PLAY contentType[%s] contentId[%s] position[%ld]",
                                           contentType, contentId, position));

        snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH, "%s%s%s%s%s%s%ld%s",
                               "#contentType=", contentType,
                               (!vodPlayback ? "#serviceId=" : ""), serviceInfo,
                               contentIdInfoMsg,
                               "#position=",position, sessionIdInfoMsg);

        NotifyLoggingEvent("MEDIA_PLAYBACK", type, INFO, msg);
    }
    else
    {
        int trickmode = speed/1000;
        snprintf(speedInfo, 5, "%s%d",
                               (trickmode < 0 ? "-X" : "X"), abs(trickmode));

        LOGGER_DBG(("Trickmode[%d] contentType[%s] contentId[%s] position[%ld]",
                                trickmode, contentType, contentId, position));
        snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                               "%s%s%s%s%s%s%ld%s%s%s",
                               "#contentType=", contentType,
                               (!vodPlayback ? "#serviceId=" : ""), serviceInfo,
                               contentIdInfoMsg,
                               "#position=", position,
                               "#speed=", speedInfo, sessionIdInfoMsg);

        NotifyLoggingEvent("MEDIA_PLAYBACK", "TRICKMODE", INFO, msg);
        isPaused = TRUE;
    }

    LOGGER_EXIT_DBG();
}

static void GetContentType(MEDIAPLAYER_CONTENT_TYPE contentType,
                                 UBYTE* content)
{
    LOGGER_ENTRY_DBG();

    size_t sizeN = 0;

    switch (contentType)
    {
        case MEDIAPLAYER_CONTENT_TYPE_LIVE:
            LOGGER_DBG(("MEDIAPLAYER_CONTENT_TYPE_LIVE"));
            sizeN = strnlen_s("LIVE", CONTENT_TYPE_LENGTH);
            strncpy_s((char*)content, CONTENT_TYPE_LENGTH, "LIVE", sizeN);
            break;
        case MEDIAPLAYER_CONTENT_TYPE_HDDPLAY:
            LOGGER_DBG(("MEDIAPLAYER_CONTENT_TYPE_HDDPLAY"));
            sizeN = strnlen_s("RECORDING", CONTENT_TYPE_LENGTH);
            strncpy_s((char*)content, CONTENT_TYPE_LENGTH, "RECORDING", sizeN);
            break;
        case MEDIAPLAYER_CONTENT_TYPE_IPVOD:
        case MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY:
            LOGGER_DBG(("MEDIAPLAYER_CONTENT_TYPE_IPVOD/MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY"));
            sizeN = strnlen_s("VOD", CONTENT_TYPE_LENGTH);
            strncpy_s((char*)content, CONTENT_TYPE_LENGTH, "VOD", sizeN);
            break;
        default:
            break;
    }

    LOGGER_EXIT_DBG();
}

static void HandleMediaEvents(MEDIAPLAYER_NOTIFY_PAYLOAD payload)
{
    LOGGER_ENTRY_DBG();

    UBYTE contentType[CONTENT_TYPE_LENGTH]= {0};
    UBYTE *contentId = NULL;
    char* diff = NULL;
    size_t sizeN = 0;
    CONTEXT_ID primary_ctx_id = CONTEXT_ID_INVALID;

    LOGGER_DBG(("contextId = %d", payload.context_id));

    if (OK != ENGAPIContextGetPrimaryContextID(&primary_ctx_id) || primary_ctx_id != payload.context_id)
    {
        LOGGER_DBG(("Ignoring secondary context notifications"));
        return;
    }

    GetContentType(payload.content_type, contentType);

    contentId = APIMalloc(MEDIAPLAYER_MAX_URL_LENGTH);

    if(!contentId)
    {
        LOGGER_ERROR_DBG(("Allocation Failed for contentId"));
        return;
    }
    memset_s(contentId, MEDIAPLAYER_MAX_URL_LENGTH, 0, MEDIAPLAYER_MAX_URL_LENGTH);

    MEDIAPLAYER_GetCurrentContentId(contentId, MEDIAPLAYER_MAX_URL_LENGTH-1);

    if (ERR_IS_OK(strstr_s((char*)contentId, MEDIAPLAYER_MAX_URL_LENGTH,
                            "http", strlen("http"), &diff))
        && (diff != NULL))
    {
        // store session handle to be used later for accessing ABR info.
        f_sessionHandle = payload.session_handle;

        // store contentType as VOD (for now) and the playback url in contentId.
        sizeN = strnlen_s("VOD", CONTENT_TYPE_LENGTH);
        strncpy_s((char*)contentType, CONTENT_TYPE_LENGTH, "VOD", sizeN);

        if (contentId != NULL)
        {
            sizeN = strnlen_s((char*)contentId, MEDIAPLAYER_MAX_URL_LENGTH);
            if (ERR_IS_NOTOK(
                   strncpy_s((char*)f_vodContentId, MEDIAPLAYER_MAX_URL_LENGTH,
                             (char*)contentId, sizeN)))
            {
               LOGGER_ERROR_DBG(("Strncpy of f_vodContentId failed!"));
            }
        }
    }

    switch (payload.event_type)
    {
        case MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE:
            UpdateStateChange(payload, contentType, contentId);
            break;

        case MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE:
            UpdatePosition(payload, contentType, contentId);
            break;

        case MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE:
            UpdateSpeed(payload, contentType, contentId);
            break;

        case MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE:
            LOGGER_DBG(( "Network connected [%d]",
                               payload.event_payload.network_status.connected));
            break;

        default:
            LOGGER_DBG(("Unknown State"));
            break;
    }

    if(contentId)
    {
        APIFree(contentId);
    }

    LOGGER_EXIT_DBG();
}

/*Callback function to get Media notification*/
static void PlatformCallback(MEDIAPLAYER_CLIENT_HANDLE clientHandle,
                                    MEDIAPLAYER_NOTIFY_PAYLOAD* payload)
{
    LOGGER_ENTRY_DBG();

    if (NULL == payload)
    {
        LOGGER_DBG(("Mediaplayer payload is NULL"));
        return;
    }

    HandleMediaEvents(*payload);

    LOGGER_EXIT_DBG();
}

void NotifyStopSession(unsigned long contextId, BOOLEAN isRBPlayback)
{
    LOGGER_ENTRY_DBG();

    UBYTE *contentId = NULL;
    MEDIAPLAYER_STREAMING_INFO streamingInfo = {0};
    char msg[MEDIAPLAYER_MAX_BLOB_LENGTH] = {0};
    UBYTE serviceInfo[MAX_TRIPLET_SIZE] = {0};
    UBYTE contentIdInfoMsg[CONTENT_ID_INFO_MSG_LENGTH] = {0};
    UBYTE sessionIdInfoMsg[LOGGER_SESSION_ID_LENGTH] = {0};
    UBYTE contentType[CONTENT_TYPE_LENGTH]= {0};
    LONG position = 0;
    int diff = 0;
    size_t sizeN = 0;
    CONTEXT_ID primary_ctx_id = CONTEXT_ID_INVALID;

    LOGGER_DBG(("contextId = %d",contextId));

    if (OK != ENGAPIContextGetPrimaryContextID(&primary_ctx_id) || primary_ctx_id != contextId)
    {
        LOGGER_DBG(("Ignoring secondary context notifications"));
        return;
    }

    contentId = APIMalloc(MEDIAPLAYER_MAX_URL_LENGTH);

    if(!contentId)
    {
        LOGGER_ERROR_DBG(("Allocation Failed for contentId"));
        return;
    }
    memset_s(contentId, MEDIAPLAYER_MAX_URL_LENGTH, 0, MEDIAPLAYER_MAX_URL_LENGTH);

    if(OK != MEDIAPLAYER_GetCurrentContentId(contentId,MEDIAPLAYER_MAX_URL_LENGTH-1))
    {
        LOGGER_ERROR_DBG(("Get current contentId failed"));
        if(contentId)
        {
            APIFree(contentId);
            contentId = NULL;
        }
        return;
    }

    LOGGER_DBG(("contentId = %s",contentId));

    if(OK != ENGAPIMEDIAPLAYERGetCurrentStreamingInfo((CONTEXT_ID)contextId,
                                                       &streamingInfo))
    {
        LOGGER_ERROR_DBG(("Get current streamingInfo failed"));
        if(contentId)
        {
            APIFree(contentId);
            contentId = NULL;
        }
        return;
    }

    LOGGER_DBG(("streamingInfo.session_handle = %d",
                                                streamingInfo.session_handle));
    LOGGER_DBG(("streamingInfo.content_type = %d",streamingInfo.content_type));

    if(OK != MPHTTPAGENT_GetCurrentPosition(&position))
    {
        LOGGER_ERROR_DBG(("MPHTTPAGENT_GetCurrentPosition failed! " \
                                        "Position will not be proper"));
        position = 0;
    }

    position = position/1000;

    LOGGER_DBG((" contentType[%d], contentId[%s], position[%d]",
                streamingInfo.content_type, contentId, position));

    GetContentType(streamingInfo.content_type, contentType);

    RetrieveDVBTripletAndContentId(contentType, contentId, serviceInfo,
                                                         contentIdInfoMsg);

    sizeN = strnlen_s((const char*)contentType, CONTENT_TYPE_LENGTH);
    if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                            "LIVE", sizeN, &diff)) && (!diff))
    {
        LOGGER_DBG(("liveSessionInfo.serviceInfo [%s] " \
                        " liveSessionInfo.sessionIdInfoMsg [%s]",
               liveSessionInfo.serviceInfo, liveSessionInfo.sessionIdInfoMsg));

        if (isRBPlayback == TRUE)
        {
            snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                       "%s%s%s%s%s%s%s",
                       "#contentType=", contentType,
                       "#serviceId=", liveSessionInfo.serviceInfo,
                       contentIdInfoMsg,
                       "#stopReason=USER_RB_STOP",
                       liveSessionInfo.sessionIdInfoMsg);
        }
        else
        {
            snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                       "%s%s%s%s%s%s%s",
                       "#contentType=", contentType,
                       "#serviceId=", liveSessionInfo.serviceInfo,
                       contentIdInfoMsg,
                       "#stopReason=USER_STOP",
                       liveSessionInfo.sessionIdInfoMsg);
        }

        // Clear the LIVE_SESSION_INFO structure.
        memset_s(&liveSessionInfo, sizeof(LIVE_SESSION_INFO),
                 0, sizeof(LIVE_SESSION_INFO));

        memset_s(f_vodStopContentInstanceIdMsg, CONTENT_INSTANCE_ID_INFO_MSG_LENGTH,
                 0, CONTENT_INSTANCE_ID_INFO_MSG_LENGTH);
    }
    else if (ERR_IS_OK(strncmp_s((char*)contentType, CONTENT_TYPE_LENGTH,
                                 "RECORDING", sizeN, &diff)) && (!diff))
    {
        RetrieveSessionInfo(contentId, contentType, sessionIdInfoMsg);

        snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                          "%s%s%s%s%s%s%s%ld%s",
                          "#contentType=", contentType,
                          "#serviceId=", serviceInfo,
                          contentIdInfoMsg,
                          "#stopReason=USER_STOP",
                          "#position=", position,
                          sessionIdInfoMsg);

        memset_s(f_vodStopContentInstanceIdMsg, CONTENT_INSTANCE_ID_INFO_MSG_LENGTH,
                 0, CONTENT_INSTANCE_ID_INFO_MSG_LENGTH);
    }
    else
    {
        // get sessionId and type of VOD playback.
        RetrieveSessionInfo(contentId, contentType, sessionIdInfoMsg);

        snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                           "%s%s%s%s%s%ld%s",
                           "#contentType=", contentType,
                           contentIdInfoMsg,
                           "#stopReason=USER_STOP",
                           "#position=", position,
                           sessionIdInfoMsg);

        memcpy_s(f_vodStopContentInstanceIdMsg, CONTENT_INSTANCE_ID_INFO_MSG_LENGTH,
                 contentIdInfoMsg, CONTENT_INSTANCE_ID_INFO_MSG_LENGTH);
    }

    NotifyLoggingEvent("MEDIA_PLAYBACK", "STOP", INFO, msg);

    if(contentId)
    {
        APIFree(contentId);
    }

    LOGGER_EXIT_DBG();
}

void NotifyStopEx(MEDIAPLAYER_STATE_PLAY_STOP_DATA* playStopData)
{
    LOGGER_ENTRY_DBG();

    char *msg = NULL;

    if ((NULL == playStopData) ||
        (0 == strlen(f_vodStopContentInstanceIdMsg)))
    {
        LOGGER_DBG(("playStopData is NULL or " \
                    "f_vodStopContentInstanceIdMsg is EMPTY! Returning..."));
        return;
    }

    msg = APIMalloc(MEDIAPLAYER_MAX_BLOB_LENGTH);
    if(!msg)
    {
        LOGGER_ERROR_DBG(("Allocation Failed for msg!"));
        return;
    }
    memset_s(msg, MEDIAPLAYER_MAX_BLOB_LENGTH, 0, MEDIAPLAYER_MAX_BLOB_LENGTH);

    LOGGER_DBG(("STATE:: MEDIAPLAYER_STATE_PLAY_STOPPED  bitRate[%lu]" \
                " playTime[%u] playbackBandwidth[%u] contentId[%s]",
                playStopData->bitrate, playStopData->play_time,
                playStopData->playback_bandwidth, f_vodStopContentInstanceIdMsg));
    snprintf((char *)msg, MEDIAPLAYER_MAX_BLOB_LENGTH,
                      "%s%lu%s%u%s%u%s",
                      "#bitRate=", playStopData->bitrate,
                      "#playTime=", playStopData->play_time,
                      "#playbackBandwidth=", playStopData->playback_bandwidth,
                      f_vodStopContentInstanceIdMsg);

    NotifyLoggingEvent("MEDIA_PLAYBACK", "STOP_EX", INFO, msg);

    if(msg)
    {
        APIFree(msg);
        msg = NULL;
    }

    LOGGER_EXIT_DBG();
}

/* Generate a string version of Mediaplayer errors seen during VOD playback and
 * determine if the error seen is a DRM error and if it is a fatal error
 * (i.e. that the playback will not recover if the error occurs). Also it
 * maps the network error reason from error reason.
 */
static const char* MapMPErrorsToString(_in_ MEDIAPLAYER_ERR_REASON errReason,
                                       _out_ int *isDRMError, _out_ int *isFatal,
                                       _out_ eNWErrorReason *nwReason, _out_ int *httpCode,
                                       _out_ eErrorCategory *errCategory)
{
    switch(errReason)
    {
        case MEDIAPLAYER_ERR_REASON_NONE:
            return "No error.";

        case MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND:           /* Play failed for content not found  */
            *httpCode = 404;
            return "Content not found.";

        case MEDIAPLAYER_ERR_SWAP_IN_PROGRESS:                   /* swap is in progress */
        case MEDIAPLAYER_EHDD_NOT_ENABLED:                       /* external disk entitlement bit is not enabled*/
        case MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE:        /* Play not allowed for resource not avaialble (like Tuner.) */
        case MEDIAPLAYER_ERR_REASON_ILLEGAL_FEATURE:             /* Play failed as it is not supported (Like MPEG-4 tune not supported on SD Zapper) */
            return "Play unsupported.";

        case MEDIAPLAYER_ERR_REASON_REQUEST_TIMED_OUT:           /* Play update for request timeout */
            *httpCode = 408;
            *nwReason = eRequestTimedOut;
            return "Play request timed out.";

        case MEDIAPLAYER_ERR_REASON_NETWORK_ERROR:               /* Play errors for network failures like connectivity lost, socket error. */
            *httpCode = 503;
            *nwReason = eIPNetworkDown;
            *errCategory = eNetwork;
            return "Network error.";

        case MEDIAPLAYER_ERR_REMOTE_ERROR:                       /* Errors generated by VOD server */
            *nwReason = eRemoteError;
            return "VOD remote server error.";

        case MEDIAPLAYER_ERR_REASON_NETWORK_INVALID_URL:         /* Play errors for network failures - Invalid url */
            *isFatal = 1;
            *nwReason = eInvalidURL;
            *errCategory = eNetwork;
            *httpCode = 400;
            return "Network failure: Invalid URL.";

        case MEDIAPLAYER_ERR_REASON_NETWORK_ACCESS_DENIED:       /* play errors for network failures - Server access denied, Proxy Error */
            *isFatal = 1;
            *nwReason = eAccessDenied;
            *errCategory = eNetwork;
            *httpCode = 403;
            return "Network failure: Access denied/proxy error.";

        case MEDIAPLAYER_ERR_REASON_NETWORK_CONNECTION_ERROR:    /* play errors for network failures - Error in connecting to Server */
            *isFatal = 1;
            *nwReason = eNetworkConnectionError;
            *errCategory = eNetwork;
            return "Network failure: Server conn. error.";

        case MEDIAPLAYER_ERR_REASON_NETWORK_CONTENT_NOT_FOUND:   /* play errors for network failures - Content not found */
            /* IRE is considered as FATAL, before playback video presents and it should be only for VSF (both linear and VOD) */
            if (FALSE == isVideoPresented)
            {
                *isFatal = 1;
            }
            *nwReason = eNetworkContentNotFound;
            *errCategory = eNetwork;
            *httpCode = 404;
            return "Network failure: Content not found.";

        case MEDIAPLAYER_ERR_REASON_DRM_PROV_CERTIFICATE_ERROR:  /* play error for network failures - provisioning certificate fetch failure */
            *isDRMError = *isFatal = 1;
            *nwReason = eContentProvError;
            *errCategory = eNetwork;
            return "Network failure: Prov Cert fetch failed.";

        case MEDIAPLAYER_ERR_REASON_DRM_LIC_CERTIFICATE_ERROR:   /* play error for network failures - license fetch failure */
            *isDRMError = *isFatal = 1;
            *nwReason = eContentLicError;
            *errCategory = eLicense;
            return "Network failure: License fetch failed.";

        case MEDIAPLAYER_ERR_REASON_DRM_PROV_UPDATE_ERROR:       /* play error for provisioning certificate update failure */
            *isDRMError = *isFatal = 1;
            *nwReason = eContentProvUpdateError;
            *errCategory = eLicense;
            return "Network failure: Prov Cert update failed.";

        case MEDIAPLAYER_ERR_REASON_DRM_LIC_UPDATE_ERROR:        /* play error for license update failure */
            *isDRMError = *isFatal = 1;
            *nwReason = eContentLicUpdateError;
            *errCategory = eLicense;
            return "Network failure: License update failed.";

        case MEDIAPLAYER_ERR_REASON_CONTENT_ERROR:               /* play errors for network failures - Unsupported HDCP TV */
            *isDRMError = *isFatal = 1;
            *nwReason = eContentExpired;
            *errCategory = eNetwork;
            return "Playback failure: Unsupported HDCP TV";

        case MEDIAPLAYER_ERR_REASON_DISK_ERROR:                  /* play errors for content expiry */
            *isFatal = 1;
            *nwReason = eContentExpired;
            *httpCode = 410;
            return "Content has expired.";

        case MEDIAPLAYER_ERR_REASON_INTERNAL_API_FAILURE:        /* play errors for internal api failure */
            *isFatal = 1;
            *nwReason = eInternalAPIError;
            *httpCode = 502;
            return "Playback failure: Internal API error.";

        case MEDIAPLAYER_ERR_REASON_UNKNOWN:                     /* Play failed for unknown reason */
        default:
            *nwReason = eUnKnownReason;
            return "Unexpected error seen.";
    }
}

/* Create Mediaplayer error string seen during VOD playback. The error
 * string consists Network error reason, Error code and Error reason string.
 * Refer VOD failure sheet in the latest Media playback error_code XL
 * for more details.
 */
static void CreateErrorString(_in_ MEDIAPLAYER_ERROR_REASON_DATA errorReasonData,
                    _out_ const char *errorStr, _out_ const char *errorStrEx)
{
    int isDRMError = 0;
    int isFatal = 0;
    int httpCode = 0;
    eNWErrorReason nwReason = eNone;
    eErrorCategory errCategory = eInternal;
    char errorReasonStr[MEDIAPLAYER_ERROR_REASON_INFO_MSG_LENGTH] = {0};
    const char* networkReason []  = {
        "\"none\"",
        "\"CRE\"",
        "\"request_timed_out\"",
        "\"remote_error\"",
        "\"invalid_url\"",
        "\"IRE\"",
        "\"access_denied\"",
        "\"network_connection_error\"",
        "\"CDE\"",
        "\"PR\"",
        "\"LIC\"",
        "\"PUE\"",
        "\"LUE\"",
        "\"NWF\"",
        "\"unknown_reason\""
    } ;
    const char* errorCategory []  = {
        "INTERNAL",
        "NETWORK",
        "LICENSE"
    } ;

    snprintf(errorReasonStr, MEDIAPLAYER_ERROR_REASON_INFO_MSG_LENGTH, "%s",
             MapMPErrorsToString(errorReasonData.failure_reason,
             &isDRMError, &isFatal, &nwReason, &httpCode, &errCategory));

    LOGGER_DBG(("errorReasonStr[%s] isDRMError [%d] isFatal [%d] " \
                "httpCode [%d] playbackBandwidth [%u] isDRMContent [%d]",
                errorReasonStr, isDRMError, isFatal, httpCode,
                errorReasonData.playback_bandwidth,
                errorReasonData.is_drm_content));

    snprintf((char *)errorStr, MEDIAPLAYER_ERROR_STRING_INFO_MSG_LENGTH,
             "#error=(%s:%s) %s#isDRMError=%d#isFatal=%d#errorCategory=%s",
             networkReason[nwReason], errorReasonData.failure_reason_str,
             errorReasonStr, isDRMError, isFatal, errorCategory[errCategory]);

    /* Sending extended logging with the following 5 fields from client*/
    snprintf((char *)errorStrEx, MEDIAPLAYER_ERROR_STRING_INFO_MSG_LENGTH,
             "#error=%s#httpCode=%d#errorCode=0#playbackBandwidth=%u#isDRMContent=%d",
             errorReasonStr, httpCode, errorReasonData.playback_bandwidth,
             errorReasonData.is_drm_content);
}

int GetPlayheadTime(void)
{
    LONG position = 0;

    // Retrieve current position.
    if (OK != ENGAPIMEDIAPLAYERGetPosition(f_sessionHandle, &position))
    {
         LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetPosition failed! " \
                         "Position will not be proper position[%d]", position));
         position = -1;
    }
    LOGGER_DBG(("Position (in ms) = [%d]", position));

    return position;
}

int GetBufferLength(void)
{
    STATUS status = ERROR;
    LONG bufferLength = 0;

    CORE_ABR_DIAGNOSTIC_INFO abrDiagnostics = {0};

    // Get buffer duration (in ms).
    status = ENGAPIDiagnosticsGetABRStreamingDiagnostics(&abrDiagnostics);
    if (status == OK)
    {
        bufferLength = abrDiagnostics.buffer_duration_in_milli;
        LOGGER_DBG(("Video buffer length = [%d]", bufferLength));
    } else {
        bufferLength = -1;
        LOGGER_DBG(("ENGAPIDiagnosticsGetABRStreamingDiagnostics failed!"));
    }

    return bufferLength;
}

double GetRenderedFramerate(void)
{
    DEVICE_NO decoder;
    VIDEO_STATUS videoState;
    double framerate = 0.0;

    decoder = GetDefaultContextDecoder();

    if (HDIGetVideoStatusXt(decoder, &videoState) == OK)
    {
        switch(videoState.frame_rate)
        {
            case VIDEO_DECODER_FRAME_RATE_29_97:
                framerate = 29.97;
                break;
            case VIDEO_DECODER_FRAME_RATE_30:
                framerate = 30;
                break;
            case VIDEO_DECODER_FRAME_RATE_50:
                framerate = 50;
                break;
            case VIDEO_DECODER_FRAME_RATE_59_94:
                framerate = 59.94;
                break;
            case VIDEO_DECODER_FRAME_RATE_60:
                framerate = 60;
                break;
            case VIDEO_DECODER_FRAME_RATE_23_976:
            case VIDEO_DECODER_FRAME_RATE_24:
                framerate = 24;
                break;
            case VIDEO_DECODER_FRAME_RATE_25:
            default:
                framerate = 25;
                break;
        }
    }
    LOGGER_DBG(("Frame rate = [%f]", framerate));

    return framerate;
}

void GetPlayStatusInfo(_out_ char* playStatusInfoMsg)
{
    MEDIAPLAYER_PLAY_STATUS_INFO* playbackStatusInfo = NULL;

    playbackStatusInfo = APIMalloc(sizeof(MEDIAPLAYER_PLAY_STATUS_INFO));
    if (!playbackStatusInfo)
    {
        LOGGER_ERROR_DBG(("Allocation Failed for playbackStatusInfo!"));
        return;
    }
    memset_s(playbackStatusInfo, sizeof(MEDIAPLAYER_PLAY_STATUS_INFO),
                              0, sizeof(MEDIAPLAYER_PLAY_STATUS_INFO));

    // Retrieve current player status.
    if (OK != ENGAPIMEDIAPLAYERGetPlayStatusInfo(f_sessionHandle, playbackStatusInfo))
    {
        LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERGetPlayStatusInfo failed!"));

        if (playbackStatusInfo)
        {
            APIFree(playbackStatusInfo);
            playbackStatusInfo = NULL;
        }

        return;
    }

    LOGGER_DBG(("ENGAPIMEDIAPLAYERGetPlayStatusInfo: current_resolution[%s], " \
                "total_segment_response_time[%u], " \
                "rebuffer_time[%u], total_segment_size[%u], click_to_play[%u], " \
                "rebuffer_count[%u], play_time[%u], playback_bandwidth[%u], " \
                "average_segment_size[%lf], average_segment_time[%lf], " \
                "average_segment_response_time[%lf], rebuffer_percentage[%lf], " \
                "bitrate[%lu]",
                playbackStatusInfo->current_resolution,
                playbackStatusInfo->total_segment_response_time,
                playbackStatusInfo->rebuffer_time,
                playbackStatusInfo->total_segment_size,
                playbackStatusInfo->click_to_play,
                playbackStatusInfo->rebuffer_count,
                playbackStatusInfo->play_time,
                playbackStatusInfo->playback_bandwidth,
                playbackStatusInfo->average_segment_size,
                playbackStatusInfo->average_segment_time,
                playbackStatusInfo->average_segment_response_time,
                playbackStatusInfo->rebuffer_percentage,
                playbackStatusInfo->bitrate));

    snprintf((char *)playStatusInfoMsg, MEDIAPLAYER_MAX_BLOB_LENGTH,
        "%s%s%s%u%s%u%s%u%s%u%s%u%s%u%s%u%s%lf%s%lf%s%lf%s%lf%s%lu%s%s",

        "#currentResolution=", playbackStatusInfo->current_resolution,
        "#totalSegmentResponseTime=", playbackStatusInfo->total_segment_response_time,
        "#rebufferTime=", playbackStatusInfo->rebuffer_time,
        "#totalSegmentSize=", playbackStatusInfo->total_segment_size,
        "#clickToPlay=", playbackStatusInfo->click_to_play,
        "#rebufferCount=", playbackStatusInfo->rebuffer_count,
        "#playTime=", playbackStatusInfo->play_time,
        "#playbackBandwidth=", playbackStatusInfo->playback_bandwidth,
        "#averageSegmentSize=", playbackStatusInfo->average_segment_size,
        "#averageSegmentTime=", playbackStatusInfo->average_segment_time,
        "#averageSegmentResponseTime=", playbackStatusInfo->average_segment_response_time,
        "#rebufferPercentage=", playbackStatusInfo->rebuffer_percentage,
        "#bitRate=", playbackStatusInfo->bitrate,
        "#contentId=", sessionInfo[CURRENT].contentInstanceId);

    if (playbackStatusInfo)
    {
        APIFree(playbackStatusInfo);
        playbackStatusInfo = NULL;
    }
}

void GetClientToken(_out_ char* clientTokenBuffer, _out_ USHORT *bufferSize)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    LOGGER_ENTRY_DBG();
    do
    {
        if (clientTokenBuffer == NULL || bufferSize == NULL)
        {
            LOGGER_ERROR_DBG(("GetClientToken failed null param"));
            break;
        }

        memset_s(clientTokenBuffer, (rsize_t)*bufferSize, 0, (rsize_t)*bufferSize);
#ifdef ENABLE_CLOUD_SYNC_SEK_UPDATE
        status = SEK_UPDATE_GetClientToken(clientTokenBuffer, bufferSize );
        if (status == SYSTEM_STATUS_OK)
        {
            LOGGER_DBG(("getClientToken received clientToken length as %d token[%s]", *bufferSize, clientTokenBuffer));
        }
        else
        {
            LOGGER_ERROR_DBG(("Failed in SEK_UPDATE_GetClientToken with status:%x", status));
        }
#endif /* ENABLE_CLOUD_SYNC_SEK_UPDATE*/
    } while (0);
    LOGGER_EXIT_DBG();
}

void NotifyFavouriteEvent(FavouriteEventType favEventType, USHORT channelId)
{
    LOGGER_ENTRY_DBG();

    STATUS status = ERROR;
    LOCATOR servLoc = {0};
    USHORT serviceNameLength = MAX_DVB_TITLE;
    UBYTE serviceName[MAX_DVB_TITLE + 1] = {0};
    UBYTE msg[FAV_LOG_LENGTH] = {0};

    status = ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber((SERVICE_CHANNEL_NUM)channelId,
                        SOURCE_TYPE_BROADCASTER, FALSE, &servLoc);
    if (status != OK)
    {
        LOGGER_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber FAILED! Returning..."));
        return;
    }

    status = ENGAPIDvbSimGetServiceName(&servLoc, serviceName, &serviceNameLength);
    if (status != OK)
    {
        LOGGER_DBG(("ENGAPIDvbSimGetServiceName FAILED! Returning..."));
        return;
    }

    switch(favEventType)
    {
        case FAVOURITE_ADDED:
            {
                LOGGER_DBG(("NotifyAdditionOfFavourite channel [%d]", channelId));

                snprintf((char *)msg, FAV_LOG_LENGTH, "#lcn=%d#serviceName=%s",
                                        channelId, serviceName);

                NotifyLoggingEvent("FAVOURITES", "FAVOURITE_ADDED", INFO, (char*)msg);
            }
            break;

        case FAVOURITE_DELETED:
            {
                LOGGER_DBG(("NotifyDeletionOfFavourite channel [%d]", channelId));

                snprintf((char *)msg, FAV_LOG_LENGTH, "#lcn=%d#serviceName=%s",
                                        channelId, serviceName);

                NotifyLoggingEvent("FAVOURITES", "FAVOURITE_DELETED", INFO, (char*)msg);
            }
            break;

        default:
            LOGGER_DBG(("Invalid fav event type! Not logging anything!"));
            break;
    }

    LOGGER_EXIT_DBG();
}

STATUS MediaEventLoggerInit(void)
{
    LOGGER_ENTRY_DBG();

    STATUS status = ERROR;

    status = ENGAPIMEDIAPLAYERRegisterClient("logger", PlatformCallback,
                                              &f_client_handle);

    LOGGER_DBG(("ENGAPIMEDIAPLAYERRegisterClient status[%d] " ,status));

    if (status == OK)
    {
        LOGGER_DBG(("ENGAPIMEDIAPLAYERRegisterClient SUCCESS client_handle_[%d]"
                                                            ,f_client_handle));

        /*To get actual and alternate lang codes and the required details*/
        status = InitAlternatelanguageCode();
        if (status != OK)
        {
            LOGGER_ERROR_DBG(("InitAlternatelanguageCode failed status: [0x%x]",
                                                                       status));
        }
    }
    else
    {
        LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERRegisterClient failed status[0x%x]",
                                                                       status));
    }

    LOGGER_EXIT_DBG();
    return status;
}

STATUS ComponentStatusLoggerInit(void)
{
    LOGGER_ENTRY_DBG();

    STATUS status = ERROR;

    status = ENGAPIAppStateRegisterComponentStatusHandler(ComponentOnStatusCallback);

    if (status == OK)
    {
        LOGGER_DBG(("ENGAPIAppStateRegisterComponentStatusHandler SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("ENGAPIAppStateRegisterComponentStatusHandler FAILURE"));
    }

    LOGGER_EXIT_DBG();
    return status;
}

void MediaEventLoggerDeInit(void)
{
    LOGGER_ENTRY_DBG();

    STATUS status = ERROR;

    if (INVALID_PLAYER_CLIENT_HANDLE != f_client_handle)
    {
        status = ENGAPIMEDIAPLAYERDeRegisterClient(f_client_handle);
        f_client_handle = INVALID_PLAYER_CLIENT_HANDLE;
        f_sessionHandle = INVALID_PLAYER_SESSION_HANDLE;
    }

    if (OK != status)
    {
        LOGGER_ERROR_DBG(("ENGAPIMEDIAPLAYERDeRegisterClient " \
                                "failed status[0x%x] \n", status));
    }
    else
    {
        LOGGER_DBG(("ENGAPIMEDIAPLAYERDeRegisterClient SUCCESS \n"));
    }

    LOGGER_EXIT_DBG();
}

static STATUS InitAlternatelanguageCode(void)
{
    STATUS status = ERROR;
    UBYTE no_of_lang_codes = 0;
    ISO639 *actual_lang_code = NULL;
    ISO639 *alternate_lang_code = NULL;

    LOGGER_ENTRY_DBG();
    do
    {
        status = CLIENT_GetNumOfAlternateLanguageCodes(&no_of_lang_codes);
        if (OK != status)
        {
            LOGGER_ERROR_DBG(("Failed to get CLIENT_GetNumOfAlternateLanguageCodes: [%d]", status));
            /*Language code not configured consider it as success case*/
            status = OK;
            break;
        }

        if (no_of_lang_codes <= 0)
        {
            /* no_of_lang_codes from config is 0, considering it as a success case*/
            LOGGER_ERROR_DBG((" no_of_lang_codes :[%d]", no_of_lang_codes));
            status = OK;
            break;
        }

        alternate_lang_code = (ISO639 *)APIMalloc((sizeof(ISO639)*no_of_lang_codes));
        if(alternate_lang_code == NULL)
        {
             LOGGER_ERROR_DBG(("Memory allocation failed alternate_lang_code [%p] ", alternate_lang_code));
             status = ERROR;
             break;
        }

        actual_lang_code = (ISO639 *)APIMalloc((sizeof(ISO639)*no_of_lang_codes));
        if(actual_lang_code == NULL)
        {
             LOGGER_ERROR_DBG(("Memory allocation failed actual_lang_code [%p] ", actual_lang_code));
             APIFree((void *)alternate_lang_code);
             alternate_lang_code = NULL;
             status = ERROR;
             break;
        }

        f_alternate_lang_codes.actual_lang_code = (ISO639 *)actual_lang_code;
        f_alternate_lang_codes.alter_lang_code = (ISO639 *)alternate_lang_code;
        f_alternate_lang_codes.no_of_lang_codes = no_of_lang_codes;

        status = CLIENT_GetAlternateLanguageCodes(&f_alternate_lang_codes);
        if(status != OK)
        {
            LOGGER_ERROR_DBG(("CLIENT_GetAlternateLanguageCodes Failure status : [%d]", status));
            APIFree((void *)actual_lang_code);
            APIFree((void *)alternate_lang_code);
            actual_lang_code = NULL;
            alternate_lang_code = NULL;
            break;
        }
        LOGGER_DBG(("CLIENT_GetAlternateLanguageCodes successfull"));
        status = OK;
    } while (0);

    LOGGER_EXIT_DBG();
    return status;
}

static void MatchLanguageCode(char* lang_code)
{
    int lang_count = 0;
    int diff = 0;
    LOGGER_ENTRY_DBG();
    for (lang_count = 0; lang_count < f_alternate_lang_codes.no_of_lang_codes; lang_count++)
    {
        f_alternate_lang_codes.actual_lang_code[lang_count];
        f_alternate_lang_codes.alter_lang_code[lang_count];
        /*Compare the actualcode in the list and update it according to the alternate code.*/
        if ((memcmp_s(&f_alternate_lang_codes.actual_lang_code[lang_count],sizeof(f_alternate_lang_codes.actual_lang_code[lang_count]) , lang_code,LANG_CODE_STR_LEN,&diff) == EOK))
        {
            if(diff == 0 )
            {
                memcpy_s(lang_code,LANG_CODE_STR_LEN, &f_alternate_lang_codes.alter_lang_code[lang_count],strnlen_s(lang_code,LANG_CODE_STR_LEN));
                LOGGER_DBG(("The alternate language code is: [%s]", lang_code));
                break;
            }
            else
            {
                LOGGER_DBG(("No match found , hence retaining the same value"));
            }
        }
    }
    LOGGER_EXIT_DBG();
}
