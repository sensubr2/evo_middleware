/*
 * =====================================================================================
 *
 *       Filename:  ppm_mock_core.c
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  10/21/2013 03:41:19 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (),
 *   Organization:
 *
 * =====================================================================================
 */
#include <stdio.h>
#include <stdarg.h>
#include <time.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* API headers */
#include "apitype.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apidev.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "nvcfg_project.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "abrdiagnostics.h"
#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

#if defined(ENABLE_MEDIA_GATEWAY) && defined(ENABLE_REF_API_SUPPORT)
#include "locator.h"
#include "systemutil_json.h"
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vws_platform.h"
#include "vwss_sp_ref_devices.h"
#include "hnsm_api.h"
#include "hnsm_srv_play_session.h"
#endif /* ENABLE_MEDIA_GATEWAY &&  ENABLE_REF_API_SUPPORT*/

#include "netutils.h"

#ifdef ENABLE_THUMBNAIL_SCRUBBING
#include "tnl_api.h"
#endif

#define CORE_LOG_BUFFER_LENGTH              (456)
#define CORE_LOG_HEADER_LENGTH              (200)
#define CORE_XDBG_MAX_LEVELS                (16)
#define CORE_XDBG_MAX_LOG_COUNT             (10000)
#define MW_SERVICES_XDBG_MAX_LOG_COUNT      (10000)
#define PROFILE_NAME        "Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps"
#define DECODED_FRAME_FILE_PATH             "/tmp/thumbnail/decoded/"
#define DECODED_FRAME_FILE_EXTN             ".ppm"

static ISO639   ISO639Language = {{'e','n','g'}};
static OPERATING_MODES stb_operating_mode = NORMAL_MODE;

/* STB volume*/
static BYTE f_left_level = 50;
static BYTE f_right_level = 50;
static BOOLEAN f_mute_state = FALSE;
static BYTE f_min_level = 0;
static BYTE f_max_level = 100;
static BOOLEAN f_balance = TRUE;


#if defined(ENABLE_MEDIA_GATEWAY) && defined(ENABLE_REF_API_SUPPORT)
#define VALID_PLAY_SESSION_HANDLE  (1)
static HNSMS_PLAY_SESSION_RESPONSE f_hnsms_play_session_resp = {0};
#endif /* ENABLE_MEDIA_GATEWAY &&  ENABLE_REF_API_SUPPORT*/

static STATUS PrintDebug(UBYTE comp_id, char *file_name, char *func_name,
                         LONG line, ULONG flags, const char *format, ...)
{
    STATUS status = OK;
    BOOLEAN IEX_flag = TRUE;

    if (IEX_flag == TRUE)
    {
        char core_log_buffer[CORE_LOG_BUFFER_LENGTH] = { 0 };
        USHORT header_length = 0;
        UBYTE index_loc;
        UBYTE err;
        BOOLEAN comp_found = FALSE;
        char *comp_name = NULL;

/*
        for(index_loc = 0; index_loc < xdbg_total_comps; index_loc++)
        {
            if(register_comp[index_loc].comp_id == comp_id)
            {
                comp_name = (char *)register_comp[index_loc].comp_name;
                comp_found = TRUE;
            }
        }
        if(comp_found)
        {
            if(!(flags & CORE_RAW_MSG_FLAG) && (comp_id != INVALID_COMP_ID))
*/
        {
            ULONG severity = (flags & 0x0000FFFF);
            static USHORT msg_no;

            header_length =
                snprintf(core_log_buffer, CORE_LOG_BUFFER_LENGTH,
                         "%04u NDS:^%ld !%s -%s <M: %s F: %s L: %ld T: %d>",
                         msg_no, 0, "DBG", comp_name, file_name, func_name,
                         line, OSGetTaskID());
            msg_no += 1;
            if (msg_no == CORE_XDBG_MAX_LOG_COUNT)
            {
                msg_no = 0;
            }

            /* if the xdebug header string exceeds the size of CORE_LOG_HEADER_LENGTH, truncate it. Add a SPACE at the end */
            if (header_length > (CORE_LOG_HEADER_LENGTH - 1))
            {
                header_length = CORE_LOG_HEADER_LENGTH - 1;
            }
            core_log_buffer[header_length] = ' ';
            header_length += 1;
        }

        (void) snprintf(core_log_buffer + header_length,
                        (CORE_LOG_BUFFER_LENGTH - header_length), "%s", format);

        printf("%s\n", core_log_buffer);
    }
    return status;
}

void CoreDebugLog(ULONG severity, const char *szFilename, long nLine,
                  const char *fun_name, const char *msg, ...)
{
    char log_buffer[CORE_LOG_BUFFER_LENGTH] = { 0 };
    char *filename = NULL;
    BOOLEAN slash_found = FALSE;
    SHORT length;
    va_list argptr;

    filename = (char *) szFilename;
    for (length = strlen(szFilename); length >= 0; length--)
    {
        if (szFilename[length] == '\\' || szFilename[length] == '/')
        {
            slash_found = TRUE;
            break;
        }
    }

    if (TRUE == slash_found)
    {
        filename = (char *) (szFilename + length + 1);
    }

    va_start(argptr, msg);

    (void) vsnprintf(log_buffer, CORE_LOG_BUFFER_LENGTH, msg, argptr);

    va_end(argptr);

    (void) PrintDebug(1, filename, (char *) fun_name, nLine,
                      severity, log_buffer);
}

void *APIMalloc(size_t size)
{
    return malloc(size);
}

void APIFree(void *p)
{
    free(p);
}

typedef struct tm tm;

static const USHORT rtc_mthday[] =
    { 31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 29 };
/*  Mar Apr May Jun Jul Aug Sep Oct Nov Dec Jan Feb */

#define FIRSTJAN1900 (15020)    /* MJD for 1 Jan 1900 */
#define FIRSTMAR (31 + 28)
#define FOURYEARS ((365*4)+1)

static void MjdToYMDWDYD(USHORT mjd, USHORT * year, UBYTE * month, UBYTE * day,
                         UBYTE * weekday, USHORT * yearday)
{
    USHORT temp, temp2;
    USHORT tmpmjd = mjd;

    tmpmjd -= FIRSTJAN1900;

    tmpmjd -= FIRSTMAR;         /* adjust to make things easier */

    temp = (USHORT) (tmpmjd / FOURYEARS);
    tmpmjd -= (USHORT) (temp * FOURYEARS);

    if ((*year = tmpmjd / 365) > 3)
    {
        *year = 3;
    }

    tmpmjd = (USHORT) (tmpmjd - (*year * 365));

    *year += (USHORT) (temp * 4);

    for (temp = 0; temp < 12; temp++)
    {
        if (tmpmjd < rtc_mthday[temp])
        {
            break;
        }
        else
        {
            tmpmjd -= rtc_mthday[temp];
        }
    }

    *day = (UBYTE) (tmpmjd + 1);
    if ((temp += 3) > 12)
    {
        temp -= 12;
        (*year)++;
    }

    /* months from 0  for compatibility with struct tm */
    *month = ((UBYTE) temp - 1);

    *weekday = ((mjd + 2) % 7) + 1;     /* calculate wday */
    /* this is calculated using the DVB */
    /* spec Annex C formulae */
    /* NB: the DVB spec states wday */
    /* to be between 1 and 7, and ANSI spec */
    /* between 0 and 6 */
    if (*weekday == 7)
    {
        *weekday = 0;           /* ANSI states Sunday as 0, not seven as in DVB spec */
    }

    /* equation for calculating mjd from year Y, month M, date D is: */
    /* if M = 1 or M = 2 then L = 1; else L = 0 */
    /* MJD=14956 + D + int[(Y-L) * 365.25] + int[(M + 1 + (L*12)) * 30.6001] */

    /* to calc the day of year, calc the MJD for the 1st Jan XXXX */
    /* and subtract this from the current MJD for year XXXX */
    temp = (USHORT) (((*year - 1) * 36525) / 100);
    temp2 = (USHORT) (((1 + 1 + (1 * 12)) * 306001) / 10000);
    temp = temp + 14956 + 1 + temp2;

    *yearday = (USHORT) (mjd - temp);
}


STATUS APIConvertNdsTimeToAnsiTime(NDS_TIME * nds_time, struct tm *ansi_time)
{
    USHORT year;
    UBYTE month;
    UBYTE day;
    UBYTE wday;
    USHORT yday;

    ansi_time->tm_sec = (UBYTE) (nds_time->mutc % 60);  /*changes time */
    ansi_time->tm_min = (UBYTE) ((nds_time->mutc % 3600) / 60);
    ansi_time->tm_hour = (UBYTE) (nds_time->mutc / 3600);

    /* calculate year/month/day/weekday/yearday from mjd */
    MjdToYMDWDYD(nds_time->mjd, &year, &month, &day, &wday, &yday);
    ansi_time->tm_mday = day;
    ansi_time->tm_mon = month;
    ansi_time->tm_year = year;
    ansi_time->tm_wday = wday;
    ansi_time->tm_yday = yday;
    ansi_time->tm_isdst = -1;   /* -1 indicates information not available */

    return (OK);
}

#define    END_OF_DAY    86400

STATUS AddSecondsToNdsTime(NDS_TIME * nds_time, LONG seconds)
{
    nds_time->mjd += (USHORT) ((seconds / END_OF_DAY) - 1);
    nds_time->mutc =
        (ULONG) ((LONG) nds_time->mutc + (END_OF_DAY + (seconds % END_OF_DAY)));
    nds_time->mjd += (USHORT) (nds_time->mutc / END_OF_DAY);
    nds_time->mutc %= END_OF_DAY;
    return (OK);
}

STATUS APIAddSecondsToNdsTime(NDS_TIME * nds_time, LONG seconds)
{
    return (AddSecondsToNdsTime(nds_time, seconds));
}

STATUS APISetTimerCallback(ULONG delay,
                           TAG user_data,
                           API_TIMER_CALLBACK timer_callback,
                           ULONG *timer_id)
{
    return (OK);
}

STATUS APIClearTimerCallback(ULONG timer_id)
{
    return (OK);
}

STATUS APIGetUtcNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms)
{
    struct timespec tsp;
    NDS_TIME temp_nds_time;

    clock_gettime(CLOCK_REALTIME, &tsp);
    AddSecondsToNdsTime(&temp_nds_time, tsp.tv_sec);

    *date = temp_nds_time.mjd;
    *time_in_ms = (temp_nds_time.mutc * 1000) + (tsp.tv_nsec/1000000);

    return (OK);
}


STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)
{
    STATUS status = ERROR;
    NDS_TIME check_nds_time;

    /* ULive00887745*/
    if(nds_time != NULL)
        status = OK;
    return status;
}

STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
    struct timespec tsp;

    clock_gettime(CLOCK_REALTIME, &tsp);
    AddSecondsToNdsTime(&nds_time, tsp.tv_sec);

    return (OK);
}

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
    struct timespec tsp;

    clock_gettime(CLOCK_REALTIME, &tsp);
    AddSecondsToNdsTime(&nds_time, tsp.tv_sec);

    return (OK);
}

typedef void (*ALARM_CALLBACK_FN)(void *);

TAG CORE_SetAlarm(ULONG delay, ALARM_CALLBACK_FN AlarmCallback)
{
    TAG ret_tag = (TAG)!NULL;
    struct timespec tsp;
    int status;
    status = clock_gettime(CLOCK_REALTIME, &tsp);
    return(ret_tag);
}

void CORE_CancelAlarm(TAG handle)
{
    return;
}

STATUS APIStrLen(const UBYTE * string,USHORT *length)
{
    *length = strlen(string);
    return OK;
}

STATUS APISetSiLang(ISO639 language)
{
    STATUS status = OK;

    return(status);

}

STATUS APIDisableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    STATUS status = OK;

    return(status);
}

STATUS APICommenceScheduleOrder(void)
{
    STATUS status = OK;

    return(status);

}

STATUS APIFinishScheduleOrder(void)
{
    STATUS status = OK;

    return(status);

}

STATUS APISetOSDLanguage(const ISO639 *lang)
{
    STATUS status = OK;

    return(status);

}

STATUS APPMGRSetISO639Language (ISO639 *iso639_language)
{
    STATUS status = ERROR;

    if (iso639_language != NULL)
    {
        memcpy (&ISO639Language, iso639_language, sizeof(ISO639));
        status = OK;
    }

    return status;
}

GCA_STATUS APICaLanguageSetCurrent(CA_ISO639 *ca_ird_language)
{
    return(GCA_OK);
}


STATUS  APISetSTBOperatingMode(OPERATING_MODES operating_mode, ULONG timer)
{
    stb_operating_mode = operating_mode;
    return OK;
}

STATUS APIGetSTBOperatingMode(OPERATING_MODES *operating_mode)
{
    *operating_mode = stb_operating_mode;
    return OK;
}

STATUS APISetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS dd_status)
{
    return OK;
}

STATUS TRANSCODER_GetNumberOfTranscoderProfiles(USHORT *num_profiles)
{
    *num_profiles = 1;
    return OK;
}

STATUS TRANSCODER_GetTranscoderProfilesProp(USHORT profile_num, TRANSCODER_PROFILE_PROP prop, TRANSCODER_PROFILE_PROP_VALUE *prop_value)
{
    STATUS ret_status = OK;

    switch(prop)
    {
        case TRANSCODER_PROFILE_PROP_PROFILE_ID:
            prop_value->val_int = 1;
            break;

        case TRANSCODER_PROFILE_PROP_PROFILE_NAME:
            strncpy((char *)prop_value->val_str.str, PROFILE_NAME, strlen(PROFILE_NAME));
            prop_value->val_str.str_len = strlen(prop_value->val_str.str);
            break;

        default:
            ret_status = NOT_OK;

        }
    return ret_status;
}
STATUS APIStrCat(UBYTE *dest, const UBYTE *src)
{
    STATUS sts = OK;
    if(dest && src)
    {
        sts = (NULL == strcat(dest,src))?ERROR:OK;
    }
    return sts;
}
STATUS APIEnquireAudioLimits(BYTE *min_level,BYTE *max_level,BOOLEAN *balance)
{
    *min_level = f_min_level;
    *max_level = f_max_level;
    *balance = f_balance;
    return OK;
}

STATUS TRANSCODER_PrintAudioEncodingFormat(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

STATUS TRANSCODER_PrintVideoEncodingFormat(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

STATUS TRANSCODER_PrintVideoEncodingProfile(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

STATUS TRANSCODER_PrintVideoEncodingProfileLevel(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

STATUS TRANSCODER_PrintAudioEncodingProfile(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

STATUS TRANSCODER_PrintAudioEncodingProfileLevel(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

STATUS TRANSCODER_PrintVideoEncodingResolution(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

STATUS TRANSCODER_PrintVideoEncodingFrameRate(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

STATUS TRANSCODER_PrintVideoEncodingAspectRatio(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

STATUS TRANSCODER_PrintMuxerBitRate(ULONG profile_indx, char *dest, int *length)
{
    return OK;
}

#if defined(ENABLE_MEDIA_GATEWAY) && defined(ENABLE_REF_API_SUPPORT)
HNSM_STATUS HNSMS_CreatePlaySession(SP_REF_DEVICES_CONTEXT *ctx,
                                            UBYTE* client_ip,
                                            HNSMS_PLAY_SESSION_RESPONSE* play_session_resp)
{
    HNSM_STATUS status = HNSM_STATUS_SUCCESS;

    if(f_hnsms_play_session_resp.hnsm_ssn_handle == 0)
    {
        ctx->play_session_handle = VALID_PLAY_SESSION_HANDLE;
        f_hnsms_play_session_resp.hnsm_ssn_handle = VALID_PLAY_SESSION_HANDLE;
        f_hnsms_play_session_resp.keep_alive_rate = 15;

        memset_s((void *)&f_hnsms_play_session_resp.param, sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS),
            0, sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS));

        play_session_resp->hnsm_ssn_handle = f_hnsms_play_session_resp.hnsm_ssn_handle;
        play_session_resp->keep_alive_rate = f_hnsms_play_session_resp.keep_alive_rate;
    }
    else
    {
        if (ctx->query_params.play_session_post_param.req_type == PLAY_SESSION_REQUEST_TYPE_TRANSFER)
        {
            status = HNSM_STATUS_MAX_TRANSFER_SESSIONS_USED;
        }
        else
        {
            status = HNSM_STATUS_MAX_STREAMING_SESSIONS_USED;
        }
    }
    return status;
}

HNSM_STATUS HNSMS_GetPlaySessionBySessionHandle(
                                            HNSMS_SESSION_HANDLE play_session_handle,
                                            UBYTE* client_ip,
                                            HNSMS_PLAY_SESSION_RESPONSE *  play_session_resp)
{
    HNSM_STATUS status = HNSM_STATUS_ERROR;

    if (f_hnsms_play_session_resp.hnsm_ssn_handle == play_session_handle)
    {
        play_session_resp->hnsm_ssn_handle = f_hnsms_play_session_resp.hnsm_ssn_handle;
        play_session_resp->keep_alive_rate = f_hnsms_play_session_resp.keep_alive_rate;

        memcpy_s((void *)&play_session_resp->param, sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS),
            (void*)&f_hnsms_play_session_resp.param, sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS));

        return HNSM_STATUS_SUCCESS;
    }
    return status;
}

HNSM_STATUS HNSMS_DeletePlaySession(SP_REF_DEVICES_CONTEXT *ctx, UBYTE* client_ip)
{
    HNSM_STATUS  status = HNSM_STATUS_ERROR;

    if(f_hnsms_play_session_resp.hnsm_ssn_handle == VALID_PLAY_SESSION_HANDLE)
    {
        f_hnsms_play_session_resp.hnsm_ssn_handle = 0;
        f_hnsms_play_session_resp.keep_alive_rate = 0;
        ctx->play_session_handle = 0;

        memset_s((void *)&f_hnsms_play_session_resp.param,
            sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS), 0,
            sizeof(SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS));
        memset_s((void *)&f_hnsms_play_session_resp.get_audio_response,
            sizeof(HNSM_PLAY_SESSION_GET_AUD_RESPONSE), 0,
            sizeof(HNSM_PLAY_SESSION_GET_AUD_RESPONSE));

        status = HNSM_STATUS_SUCCESS;
    }
    return status;
}

HNSM_STATUS HNSMS_KeepAlivePlaySession(HNSMS_SESSION_HANDLE hnsm_ssn_handle, UBYTE* client_ip)
{
    HNSM_STATUS  status = HNSM_STATUS_ERROR;

    if(hnsm_ssn_handle == f_hnsms_play_session_resp.hnsm_ssn_handle)
    {
        status = HNSM_STATUS_SUCCESS;
    }
    return status;
}

#endif /* ENABLE_MEDIA_GATEWAY &&  ENABLE_REF_API_SUPPORT*/

STATUS CLIENT_GetDefaultFavUserName(USHORT user_index, UBYTE *user_name)
{
    return OK;
}

UBYTE CLIENT_GetMaxParentalRatingValue(void)
{
    return 0;
}

BOOLEAN CLIENT_AreUserRestrictionsManagedByMW(void)
{
    return TRUE;
}

STATUS APISetVolume(BYTE left_level,BYTE right_level)
{
    f_left_level = left_level;
    f_right_level = right_level;

    return OK;
}

STATUS APISetMuteStatus(BOOLEAN mute)
{
    f_mute_state = mute;
    return OK;
}

STATUS APIGetVolume(BYTE *left_level,BYTE *right_level)
{
    *left_level = f_left_level;
    *right_level = f_right_level;
    return OK;
}

STATUS APIGetMuteStatus(BOOLEAN *mute)
{
    *mute = f_mute_state;
    return OK;
}

STATUS APIGetPnPDeviceInfoList (PNP_DEVICE_INFO_EX *pnp_dev_info,USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type)
{
    return OK;
}

STATUS APIPnPGetDevicePartitionType( UBYTE device_number , PNP_PARTITION_TYPE *partition_type)
{
    *partition_type = PNP_PARTITION_TYPE_FAT32;
    return OK;
}

STATUS APIGetDownloadDeliveryDesc(DELIVERY_DESC *delivery)
{
    STATUS status = ERROR;

    if(delivery != NULL)
    {
        delivery->tag = SATELLITE_DELIVERY_TAG;
        delivery->network.satellite.modulation = 0;
        delivery->network.satellite.west_east_flag = SATELLITE_WEST;
        delivery->network.satellite.polarisation = DVB_POLARISATION_H;
        delivery->network.satellite.FEC_inner = DVB_FEC_INNER_1_2;

        status = OK;
    }

    return status;
}

STATUS APIGetOSTime(ULONG *ticks)
{
    *ticks = 100;
    return (OK);
}

STATUS APIWifiGetParam(UBYTE device_number, WIFI_GET_PARAM_TYPE get_param_type, WIFI_GET_PARAM *get_param)
{
    get_param->credentials->ap_connect.encryption_type;
    return OK;
}

STATUS CLIENT_GetLanguageSupportedStatus(_in_ char const* lang_code,
                                                            _out_ BOOLEAN* status)
{
    *status = TRUE;
    return OK;
}

STATUS CLIENT_GetSubtLangSupportedStatus(_in_ char const* lang_code,
                                                        _out_ BOOLEAN* status)
{
    *status = TRUE;
    return OK;
}

STATUS CLIENT_GetClientNetworkInfoByIndex(_in_ USHORT client_index,
    _out_ CLIENT_NETWORK_INFO *info)
{
    return OK;
}

STATUS CLIENT_GetClientNetworkInfoByNetworkID( _in_ USHORT network_id,
    _out_ CLIENT_NETWORK_INFO *info)
{
    STATUS status = ERROR;

    if(info != NULL)
    {
        memset_s((void *)info, sizeof(CLIENT_NETWORK_INFO), 0, sizeof(CLIENT_NETWORK_INFO));
        info->network_id = network_id;
        status = OK;
    }
    return status;
}

BOOLEAN CLIENT_IsEditableEntryPoint(USHORT entry_point_index)
{
    return TRUE;
}

STATUS CLIENT_GetSATCRDevicesInfo(_out_ SATCR_DEVICE_INFO **satcr_info,
    _in_ USHORT *num_devices)
{
    SATCR_DEVICE_INFO sat_dev_info = {0};

    *satcr_info = &satcr_info;
    *num_devices = 1;

    return OK;
}


UBYTE CLIENT_GetIEC958AudioDelay(void)
{
    UBYTE audio_delay = 0;
    return audio_delay;
}

UBYTE CLIENT_GetHDMIAudioDelay(void)
{
    UBYTE audio_delay = 0;
    return audio_delay;
}

BOOLEAN CLIENT_Audio_Control_Supported(void)
{
    BOOLEAN enable = TRUE;
    return enable;
}

STATUS NUGetCurrentIPInterfaceStatus(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS *ip_status)
{
    return OK;
}

USHORT CLIENT_GetDefaultDeliveryRegionId(LNB_DEVICE lnb_mode)
{
    USHORT delivery_region_id = 0;
    return delivery_region_id;
}

void CLIENT_GetDefaultFrontEndType(_out_ UBYTE *num_front_end,
    _out_ ULONG **default_front_end_type)
{
    static ULONG front_end_type[] = { SATELLITE_FRONTEND };

    *num_front_end = 1;
    *default_front_end_type = front_end_type;
}

BOOLEAN CLIENT_IsSwDownloadEMMFromPersistenceEnabled(void)
{
    return FALSE;
}

BOOLEAN CLIENT_IsSwDownloadEMMFromRAMEnabled(void)
{
    return FALSE;
}

#ifdef FP_LED_BREATH_SUPPORT
STATUS APISetFrontPanelBreathIndicator(UBYTE indicator, BOOLEAN on)
{
    return OK;
}
#endif

STATUS WifiGetActiveWiFiDeviceName(UBYTE* wifi_name)
{
    strcpy(wifi_name,"eth3");
    return OK;
}

#ifdef FEATURE_WIFI_AP_SUPPORT
STATUS WifiGetAccessPointInterfaceName(UBYTE* wifi_name)
{
    strcpy(wifi_name,"eth3");
    return OK;
}

#endif
STATUS ConvertHexToDecArray(UBYTE *hex_string,USHORT hex_string_len,UBYTE *dec_array,USHORT dec_array_len)
{
    STATUS status = ERROR;
    /* Initializing base value to 1, i.e 16^0 */
    ULONG base = 1;
    SHORT i=0;
    ULONG dec_val = 0;
    /* input string length max can be of 8 digits,output buffer length has to be 2 digits over input string
    and 1 for NULL character so a difference of 3 has to be there between input and putput buffer length */
    if((hex_string == NULL)||(dec_array == NULL)||(hex_string_len > 8)||(dec_array_len < (hex_string_len + 3)))
    {
        return status;
    }

    for (i=hex_string_len-1; i>=0; i--)
    {
        if (hex_string[i]>='0' && hex_string[i]<='9')
        {
            dec_val += (hex_string[i] - 48)*base;
            base = base * 16;
        }
        else if (hex_string[i]>='A' && hex_string[i]<='F')
        {
            dec_val += (hex_string[i] - 55)*base;
            base = base*16;
        }
        else if (hex_string[i]>='a' && hex_string[i]<='f')
        {
            dec_val += (hex_string[i] - 87)*base;
            base = base*16;
        }
    }
    snprintf(dec_array,dec_array_len,"%lu",dec_val);

    status = OK;
    return status;
}

void APIUpdateIRKeyPostingStatus (BOOLEAN ir_key_status)
{
    /* set ir_key_status to core global variable*/
    return;
}

void APIResetSTB ()
{
    return;
}

STATUS AbrDiag_ReadAVCUDiagnostics(AVCU_ABR_DIAGNOSTICS * avcu_diags)
{
    uint32_t periodIndex, streamIndex;

    avcu_diags->sample_buffer_size = 0;
    avcu_diags->last_position_delivered_by_abr = 0;
    avcu_diags->last_position_delivered_to_ms = 0;
    avcu_diags->drm_provision_complete = 0;
    avcu_diags->license_fetch_time_avg = 0;
    avcu_diags->license_fetch_last_error = 0;
    avcu_diags->license_fetch_num_failures = 0;
    avcu_diags->decryption_time_average = 0.0;
    avcu_diags->content_type = 0;
    avcu_diags->hls_type = 0;
    avcu_diags->drm_type = 0;
    avcu_diags->max_video_segment_size = 0U;

    memset(g_avcu_diagnostics.segment_first_position, ILLEGAL_SEGMENT_POSITION, CORE_MAX_ABR_STREAM_TYPE);
    memset(g_avcu_diagnostics.segment_index, ILLEGAL_STREAM_ID, CORE_MAX_ABR_STREAM_TYPE);
    memset(g_avcu_diagnostics.segment_start_time, ILLEGAL_SEGMENT_TIME, CORE_MAX_ABR_STREAM_TYPE);
    memset(g_avcu_diagnostics.segment_presentation_time, ILLEGAL_SEGMENT_TIME, CORE_MAX_ABR_STREAM_TYPE);

    for(periodIndex = 0U; periodIndex < MAX_NUMBER_OF_PERIOD_TO_COMPARE; periodIndex++)
    {
        memset(g_avcu_diagnostics.streamChangeInfo[periodIndex].periodId, 0, MAX_PERIOD_ID_SIZE);
        for(streamIndex = 0U; streamIndex < MAX_NO_OF_VIDEO; streamIndex++)
        {
            avcu_diags->streamChangeInfo[periodIndex].avcu_video_stream_info[streamIndex].streamId = -1;
            memset(avcu_diags->streamChangeInfo[periodIndex].avcu_video_stream_info[streamIndex].codecName, 0, MAX_CODEC_SIZE);
        }
        for(streamIndex = 0U; streamIndex < MAX_NO_OF_AUDIO; streamIndex++)
        {
            avcu_diags->streamChangeInfo[periodIndex].avcu_audio_stream_info[streamIndex].streamId = -1;
            memset(avcu_diags->streamChangeInfo[periodIndex].avcu_audio_stream_info[streamIndex].codecName, 0, MAX_CODEC_SIZE);
            memset(avcu_diags->streamChangeInfo[periodIndex].avcu_audio_stream_info[streamIndex].language, 0, MAX_LANG_SIZE);
        }
        for(streamIndex = 0U; streamIndex < MAX_NO_OF_SUBTITLE; streamIndex++)
        {
            avcu_diags->streamChangeInfo[periodIndex].avcu_subtitle_stream_info[streamIndex].streamId = -1;
            memset(avcu_diags->streamChangeInfo[periodIndex].avcu_subtitle_stream_info[streamIndex].codecName, 0, MAX_CODEC_SIZE);
            memset(avcu_diags->streamChangeInfo[periodIndex].avcu_subtitle_stream_info[streamIndex].language, 0, MAX_LANG_SIZE);
        }
    }

    return OK;
}

STATUS AbrDiag_ReadMSDiagnostics(MEDIASTREAMER_ABR_DIAGNOSTICS *ms_diags)
{
    ms_diags->video_buffer_size = 0;
    ms_diags->audio_buffer_size = 0;
    ms_diags->subtitle_buffer_size = 0;

    ms_diags->video_buffer_used = 0;
    ms_diags->audio_buffer_used = 0;
    ms_diags->subtitle_buffer_used = 0;

    ms_diags->decoder_buffer_size_video = 0;
    ms_diags->decoder_buffer_size_audio = 0;
    ms_diags->decoder_buffer_size_subtitles = 0;

    ms_diags->decoder_buffer_usage_video = 0;
    ms_diags->decoder_buffer_usage_audio = 0;
    ms_diags->decoder_buffer_usage_subtitles = 0;

    ms_diags->video_buffer_buffering_state = 0;
    ms_diags->audio_buffer_buffering_state = 0;
    ms_diags->subtitle_buffer_buffering_state = 0;

    ms_diags->video_buffer_pump_state = 0;
    ms_diags->audio_buffer_pump_state = 0;
    ms_diags->subtitle_buffer_pump_state = 0;

    ms_diags->video_position_displayed_by_decoder = 0;
    ms_diags->video_position_written_to_decoder = 0;

    ms_diags->audio_position_written_to_decoder = 0;

    return OK;
}

STATUS AbrDiag_ReadXPVRADReportCount(XPVR_AD_REPORTING_DIAGNOSTICS_LIST *xpvr_diags)
{
    xpvr_diags->ad_report_event_count = 1;
    return OK;
}

STATUS AbrDiag_ReadXPVRDiagnostics(XPVR_AD_REPORTING_DIAGNOSTICS_LIST *xpvr_diags)
{
    STATUS status = NOT_OK;
    int ad_report_index = 0;
    XPVR_AD_REPORTING_DATA *reporting_data_iterator_dest = xpvr_diags->ad_reporting_diag;

    for(ad_report_index = 0;ad_report_index < xpvr_diags->ad_report_event_count;ad_report_index++)
    {
        reporting_data_iterator_dest->ad_start_position = 0;
        strcpy_s(reporting_data_iterator_dest->event_type,"adevent");
        strcpy_s(reporting_data_iterator_dest->http_request_status,"invalid");
        reporting_data_iterator_dest->http_response_status = 0;
        reporting_data_iterator_dest->ad_event_report_position = 0;
        reporting_data_iterator_dest = reporting_data_iterator_dest + 1;
    }
    status = OK;

    return status;
}

#ifdef ENABLE_THUMBNAIL_SCRUBBING
STATUS AbrDiag_ReadTNLIframeInitCount(uint32_t *tnl_iframe_init_count)
{
    *tnl_iframe_init_count = 1;
    return OK;
}

STATUS AbrDiag_ReadTNLDiagnostics(TNL_DIAGNOSTICS *tnl_diags)
{
    tnl_diags->total_num_of_iframes = 1;

    tnl_diags->iframe_info_per_period[0].period_duration = 0;
    tnl_diags->iframe_info_per_period[0].segment_count = 0;

    tnl_diags->actual_segment_window.start_index = -1;
    tnl_diags->actual_segment_window.end_index = -1;

    tnl_diags->desired_segment_window.start_index = -1;
    tnl_diags->desired_segment_window.end_index = -1;

    tnl_diags->decode_segment_window.start_index = -1;
    tnl_diags->decode_segment_window.end_index = -1;

    tnl_diags->last_decode_request_from_app.start_index = -1;
    tnl_diags->last_decode_request_from_app.segment_count = 0;

    return OK;
}

STATUS Player_DecodeAndCleanUp_Thumbnail(TNL_DCANDCL_REQ *dcandcl_req,TNL_DECODE_RESP *decode_resp)
{
    STATUS ret_status = OK;
    int indx = 0;

    if((dcandcl_req == NULL) || ((dcandcl_req->segment_count > 0) && (decode_resp == NULL)))
    {
        /* Invalid parameters */
        ret_status = NOT_OK;
    }
    else
    {
        for(indx = 0;indx < dcandcl_req->segment_count;indx++)
        {
            /* Just passing same index as in request. In actuals some indexes could be missing */
            decode_resp[indx].frame_indx = dcandcl_req->start_segment+indx;
            /* Pass index * 6, 1 frame per 6secs */
            decode_resp[indx].frame_pos = decode_resp[indx].frame_indx * 6;
            /* Fill all file names. */
            sprintf(decode_resp[indx].frame_url, "%s%04d%s", DECODED_FRAME_FILE_PATH, indx, DECODED_FRAME_FILE_EXTN);
        }
    }

    return ret_status;
}
#endif

