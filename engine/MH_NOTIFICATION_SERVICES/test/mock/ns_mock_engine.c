#include <stdlib.h>

#include "type.h"
#include "device.h"

/* XTV include */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"

#include "apidev.h"

#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#if 0
/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* MSP includes */
#include "mspif.h"
#endif /* 0 */

/*LPS*/
#include "lpsapi_util.h"
/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "corestubs.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "bluetooth.h"
//#include "dlna.h"
//#include "session.h"
#include "data2ird.h"
#include "xtvappengclient.h"
//#include "clientdef.h"
#ifdef FEATURE_ENABLE_HEP_SUPPORT
#include "appevent.h"
#endif /*FEATURE_ENABLE_HEP_SUPPORT*/

#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"

#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "parental.h"
#include "videoguard.h"
#include "stream.h"
#include "mgwclient.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "cmc_util.h"

/* For Logger */
#include "applog.h"

#define DVB_LAST_PRE (0x1F)
#define SHIFT_BYTE (8)
#define HEX_BYTE_LENGTH   (2)

SignalLockCallback f_test_tms_signal_lock_callback = NULL;
ServiceListUpdateClBk f_test_tms_servicelist_update_callback = NULL;
TMSCAStatusHandler f_test_tms_ca_status_callback = NULL;
ItvLoadStartHandler f_test_tms_itv_start_hanlder = NULL;


STATUS
    ENGAPITransportStreamRegisterSignalLockHandler(_in_ USHORT tuner_id,
        _in_ SignalLockCallback handler)
{
    return OK;
}

void
    ENGAPITransportStreamRegisterTMSSignalLockHandler(_in_ SignalLockCallback handler)
{
    f_test_tms_signal_lock_callback = handler;
    return;
}

void ENGAPIVideoguardRegisterTMSCAStatusHandler(_in_ TMSCAStatusHandler handler)
{
    f_test_tms_ca_status_callback = handler;
    return;
}

void ENGAPISystemRegisterItvLoadStartHandler(_in_ ItvLoadStartHandler handler)
{
    f_test_tms_itv_start_hanlder  = handler;
    return;
}

void ENGAPIDvbSimRegisterTMSTOTUpdateHandler(_in_ TOTUpdateClBk clbkFunc)
{
    return;
}

void ENGAPIDvbSimRegisterTMSTDTUpdateHandler(_in_ TDTUpdateClBk clbkFunc)
{
    return;
}

void ENGAPIHdtvRegisterTMSHdcpStatusHandler(_in_ TMSHdcpStatusHandler handler)
{
    return;
}

STATUS ENGAPITransportStreamRegisterSignalInformationMonitoringHandler(_in_ SignalInformationMonitoringCallback handler)
{
    XSTATUS     status      =   XSTATUS_OK;
    return status;
}
#ifdef FEATURE_PLUGGABLE_DEVICE
void ENGAPIPluggableDeviceRegisterTMSStorageDeviceStatusHandler(_in_ StorageDeviceStatusHandler handler)
{
    return;
}
#endif

void ENGAPIDvbSimRegisterTMSServiceListUpdateHandler(
        _in_ ServiceListUpdateClBk clbkFunc)
{
    f_test_tms_servicelist_update_callback = clbkFunc;
    return;
}

static STATUS GetISO639LangAndSystemStringEncoding(_in_ ULONG lang_code,
    _out_ SYSTEMSTRING_Encoding *str_encod, _out_ SYSTEMLANG_ISO639 *str_lang)
{
    STATUS status = OK;

    printf("GetISO639LangAndSystemStringEncoding lang code = 0x%x\n", lang_code);

    switch (lang_code)
    {
        case 0x100001:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_1;
            break;
        case 0x100002:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_2;
            break;
        case 0x100003:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_3;
            break;
        case 0x100004:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_4;
            break;
        case 0x0:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_6937_DVB;
            break;
        case DVB_CYRILLIC_PRE:
        case 0x100005:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_RUSSIAN;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_5;
            break;
        case DVB_ARABIC_PRE:
        case 0x100006:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*arabic*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_6;
            break;
        case DVB_GREEK_PRE:
        case 0x100007:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;/*greek*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_7;
            break;
        case DVB_HEBREW_PRE:
        case 0x100008:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_HEBREW;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_8;
            break;
        case DVB_LATIN5_PRE:
        case 0x100009:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_9;
            break;
        case DVB_LATIN6_PRE:
        case 0x10000a:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_10;
            break;
        case DVB_THAI_PRE:
        case 0x10000b:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*thai*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_11;
            break;
        case DVB_INDIAN_PRE:
        case DVB_LATIN7_PRE:
        case 0x10000d:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*baltic*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_13;
            break;
        case DVB_CELTIC_PRE:
        case 0x10000e:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*celtic*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_14;
            break;
        case DVB_LATIN9_PRE:
        case 0x10000f:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Western European*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_15;
            break;
        case DVB_UNICODE_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*BMP(Unicode)*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_10646_1;
            break;
        case DVB_KOREAN_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_KOREAN; /*Korean*/
            *str_encod = SYSTEMSTRING_ENCODING_KSC5601_1987;
            break;
        case DVB_GB2312_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Simplified Chinese*/
            *str_encod = SYSTEMSTRING_ENCODING_GB_2312_1980;
            break;
        case DVB_BIG5_TRADITIONAL_CHINESE_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Traditional Chinese*/
            *str_encod = SYSTEMSTRING_ENCODING_BIG5_10646_1;
            break;
        case DVB_UTF8_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;
            *str_encod = SYSTEMSTRING_ENCODING_UTF8_10646_1;
            break;
        default:
            printf("GetISO639LangAndSystemStringEncoding: Unhandled Language code: 0x0%x\n",
                   lang_code);
            status = ERROR;
            break;
    }

    printf("GetISO639LangAndSystemStringEncoding: Language: 0x0%x,"
           " Encoding: %ld, status: %d\n",*str_lang, *str_encod, status);

    return status;
}

static STATUS GetStringProperties(_in_ UBYTE *encoded_string, _out_ SYSTEMSTRING_Encoding *str_encod,
    _out_ SYSTEMLANG_ISO639 *str_lang,_out_ ULONG *lang_code_length)
{
    ULONG language_code = 0;
    STATUS status = ERROR;

    if ((DVB_CYRILLIC_PRE <= encoded_string[0]) && (DVB_LAST_PRE >= encoded_string[0]))
    {
        /* If first byte is 0x10 in that case it is a 3 byte language code. This is as per the A4 table
           given in DVB specification */
        if (DVB_8859_EXT_PRE == encoded_string[0]) {
            language_code = encoded_string[0];
            language_code <<= SHIFT_BYTE;
            (*lang_code_length)++;
            language_code |= encoded_string[*lang_code_length];
            language_code <<= SHIFT_BYTE;
            (*lang_code_length)++;
        }
        language_code |= encoded_string[*lang_code_length];
        (*lang_code_length)++;
    }

    status = GetISO639LangAndSystemStringEncoding(language_code, str_encod, str_lang);

    return status;
}

STATUS ENGAPICmcUtilGetUtf8StringFromDvbString(_in_ UBYTE *encoded_string,
                        _out_ UBYTE **utf8_string, _out_ ULONG *utf8_str_length)
{
    STATUS status = ERROR;
    SYSTEMSTRING_Encoding str_encod = SYSTEMSTRING_ENCODING_UNDEF;
    SYSTEMLANG_ISO639 str_lang = SYSTEMLANG_ISO639_ANY;
    SYSTEM_STATUS sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMSTRING_Handle string_handle = SYSTEMSTRING_NULL_HANDLE;
    ULONG lang_code_length = 0;
    ULONG buff_length = 0;

    status = GetStringProperties(encoded_string, &str_encod, &str_lang, &lang_code_length);

    if (status == OK)
    {
        status = ERROR;
        /* Get the string length after skipping the language code. */
        APIStrLen(&(encoded_string[lang_code_length]), (USHORT *)&buff_length);

        sys_status = SYSTEMSTRING_CreateLong(&(encoded_string[lang_code_length]), buff_length,
                      str_encod, str_lang, TRUE, &string_handle);

        printf("ENGAPICmcUtilGetUtf8StringFromDvbString: sys_status: [%x] handle: [%x]\n",
               sys_status, string_handle);

        if (string_handle != SYSTEMSTRING_NULL_HANDLE && sys_status == SYSTEMSTRING_STATUS_OK)
        {
            buff_length = 0;
            sys_status = SYSTEMSTRING_GetByteLength(string_handle,
                      SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&buff_length);

            if (buff_length != 0 && sys_status == SYSTEMSTRING_STATUS_OK)
            {
                /* Allocates memory for the utf8 string. */
                *utf8_string = (UBYTE *)APIMalloc(buff_length * sizeof(UBYTE));
                if (*utf8_string != NULL)
                {
                    memset(*utf8_string, 0, (buff_length * sizeof(UBYTE)));
                    sys_status = SYSTEMSTRING_GetBytes(string_handle, SYSTEMSTRING_ENCODING_UTF8,
                    buff_length, (uint32_t*)utf8_str_length, *utf8_string);
                    if (sys_status == SYSTEMSTRING_STATUS_OK)
                    {
                        status = OK;
                    }
                }
            }
            SYSTEMSTRING_Destroy(string_handle);
        }
    }

    return status;
}

STATUS ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber(ULONG message_number,
        UBYTE* message)
{
    STATUS status = OK;

    do
    {
        if (NULL == message)
        {
            status = ERROR;
            break;
        }

        if (message_number == APP_CA_MSG_OVER_AIR_OSD)
        {
            APIStrnCpy(
                message,
                "Test ------------------------------------------------------------- Over Air Message with maximum lenghth of 128 chareacters",
                APP_CA_MSG_TEXT_MAX_SIZE);
        }
        else
        {
            APIStrnCpy(message, "Test CA Message--------", APP_CA_MSG_TEXT_MAX_SIZE);
        }
    } while(0);

    return status;
}


STATUS  ENGAPITransportStreamGetContextTuningStatus(_in_ CONTEXT_ID context_id, _out_ TUNING_STATUS* status)
{
      *status = TUNING_STATUS_NOT_LOCKED;
     return OK;
}


STATUS ENGAPIVideoguardGetCAStatus (_in_ CONTEXT_ID context_id, _in_ VIDEOGUARD_CA_STATUS * ca_status)
{
     ca_status->msg_number  = APP_CA_MSG_INSERT_CARD;
     return OK;
}

XSTATUS
    ENGAPIStreamStateGetCurrentDecoderInfoEx ( _in_ CONTEXT_ID context_id,
                _out_ XCONNECTION * xconnection, _out_ STREAM_TYPE * stream_type)
{
    *xconnection = 100;
    *stream_type = STREAM_TYPE_LIVE;

    return XSTATUS_OK;
}

XSTATUS
    ENGAPIStreamStateGetPlayPosition(_in_ XCONNECTION xconnection, _out_ LONG *position)
{
    *position = 0;
    return XSTATUS_OK;
}
XSTATUS ENGAPIStreamStateGetSpeed(_in_ XCONNECTION xconnection, _out_ LONG *speed)
{
    *speed = 500;

    return XSTATUS_OK;
}
XSTATUS
    ENGAPIStreamStateGetCurrentDecoderLocatorEx(_in_ CONTEXT_ID context_id,
                    _out_ LOCATOR *locator)
{
    locator->loc.srv_ref.service_id             =   500;
    locator->loc.srv_ref.transport_stream_id    =   1;
    locator->loc.srv_ref.original_network_id    =   2;
    locator->loc_type                           = LOCATOR_TYPE_DVB_SERVICE;

    return XSTATUS_OK;
}

STATUS
    ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id)
{
    *context_id = 1;

    return OK;
}

XSTATUS  ENGAPIXtvEimIsDownloadEvent(_in_  LOCATOR* xtv_event_loc,
                                            _out_ BOOLEAN* is_download)
{
return XSTATUS_OK;
}

STATUS ENGAPIDiagnosticsGetCaChipId(_out_ UBYTE* ca_chip_id,_out_ ULONG* number_of_valid_bytes)
{
    *number_of_valid_bytes = 1;/*might have to re-visit this later*/
    *ca_chip_id = "0";
    return XSTATUS_OK;
}

XSTATUS ENGAPIStreamStateGetCurrentDecoderStreamState(_in_ CONTEXT_ID context_id,
                            _out_ STREAM_STATE* current_stream_state)
{
	current_stream_state = 1;
	return XSTATUS_OK;
}
XSTATUS ENGAPIStreamGetAudioTrackCount(_out_ USHORT* audio_tracks_count, _in_  XCONNECTION xconn)
{
    XSTATUS xstatus = XSTATUS_OK;
    *audio_tracks_count = 2;

    return xstatus;
}
XSTATUS ENGAPIStreamGetActiveAudioTrack(_out_ USHORT *audio_index, _in_ XCONNECTION xconn)
{
    XSTATUS xstatus = XSTATUS_OK;

    *audio_index = 1;

    return xstatus;
}

XSTATUS ENGAPIStreamGetAudioTrackDesc(_in_ USHORT audio_index,
        _out_ ENGINE_AUDIO_DESC* engine_audio_desc, _in_  XCONNECTION xconn)
{
    XSTATUS xstatus = XSTATUS_OK;
    if(audio_index == 0)
    {
        strncpy(engine_audio_desc->lang.lang, "eng", 3);
    }
    if(audio_index == 1)
    {
        strncpy(engine_audio_desc->lang.lang, "hin", 3);
    }

    return xstatus;
}

STATUS APPBASE_Itoa(_in_ ULONG number, _out_ UBYTE *buf, _in_ UBYTE base)
{
    STATUS              status          = ERROR             ;
    ULONG               new_num         = number            ;
    UBYTE               char_count      = 1                 ;

    while (new_num >= base)
    {
        new_num = new_num/base;
        ++char_count;
    }

    new_num = number;

    buf[char_count] = 0x00;
    while (char_count != 0)
    {
        if ((base > 10) && ((new_num%base) > 9))
        {
            buf[--char_count] = (UBYTE)(new_num%base) - 10 + 'A';
        }
        else
        {
            buf[--char_count] = (UBYTE)(new_num%base) + '0';
        }
        new_num = new_num / base;
    }

    status = OK;
    return status;
}

SYSTEM_STATUS VWSS_UTIL_MapLangCodeToLanguageName(_in_ UBYTE *lang_code, _out_ UBYTE *language_name)
{
    SYSTEM_STATUS status;
    return status;
}

void ENGAPIWifiRegisterTMSStatusHandler(_in_ NotifyWifiStatusCallBack wifiStatusHandler)
{
    return;
}

STATUS VIDEOGUARD_GetParentalRating(_in_ TAG private_data , UBYTE *parental_rating)
{
    *parental_rating = 11;
    return OK;
}

BOOLEAN VIDEOGUARD_IsCurrentServiceScrambled(void)
{
    return TRUE;
}

void ENGAPIRegisterTMSBluetoothPairingStatusHandler(_in_ NotifyBluetoothPairingStatusCallBack tmsbBluetoothPairingStatusHandler)
{
    return;
}

void ENGAPIRegisterTMSBluetoothDeviceDiscoveryUpdateHandler(
    _in_ NotifyBluetoothDiscoveryUpdateCallback tmsBluetoothDiscoveryUpdateHandler)
{
    return;
}

void ENGAPIRegisterTMSBluetoothScanningStatusHandler(
    _in_ NotifyBluetoothScanningStatusCallback tmsBluetoothScanningStatusHandler)
{
    return;
}
void ENGAPIBluetoothRegisterTMSConnectStatusHandler(_in_ NotifyBluetoothDeviceConnectStatusCallack tmsbluetoothConnectStatusHandler)
{
    return;
}

void ENGAPIBluetoothRegisterTMSAutoConnectRequestHandler(_in_ NotifyBluetoothDeviceAutoConnectRequestcallback tmsbluetoothAutoConnectStatusHandler)
{
    return;
}

void ENGAPIRegisterTMSMgwClientAuthenticationStatusHandler(_in_ MgwClientAuthenticationStatusCallback handler)
{
   return;
}

void ENGAPIBluetoothRegisterTMSDisconnectStatusHandler(_in_ NotifyBluetoothDeviceConnectStatusCallack tmsbluetoothDisconnectStatusHandler)
{
    return;
}
void ENGAPIRegisterTMSMgwClientConnectStatusHandler(_in_ MgwClientConnectStatusCallback handler)

{
    return;
}

void TIMEUTIL_GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    nds_time->mjd  = 0;
    nds_time->mutc = 40587; /*MJD of 01 JAN 1970*/
}

void ENGAPIStorageRegisterTMSSettingsChangeHandler(StorageSettingsChangeTMSCallback callback)
{
    return;
}

void ENGAPISystemRegisterTMSSettingsChangeHandler(SystemSettingsChangeTMSCallback callback)
{
    return;
}

STATUS ENGAPIStorageGetAudioVolume(_out_ USHORT *percentage_level)
{
    *percentage_level = 60;

    return OK;
}

STATUS ENGAPISystemGetMuteState(_out_ BOOLEAN *is_mute)
{
    is_mute = 1;

    return OK;
}

STATUS ENGAPIVideoguardGetCountryAndRegion(_out_ COUNTRY_CODE *country_code, _out_ UBYTE *regionID)
{
    return OK;
}


STATUS
    ENGAPIDiagnosticsGetSoftwareDiagnostics(_out_ DIAGNOSTICS_SOFTWARE* software_diagnostics,
        _in_ DIAGNOSTICS_COMPONENT_TYPE component_id )
{
    if (software_diagnostics != NULL)
    {
        APIStrnCpy(software_diagnostics->componentVersionByteArray,
                   "DummySWVersionString",
                   VERSION_STRING_SIZE);
    }
    return OK;
}

STATUS
    ENGAPIDiagnosticsGetDriverDiagnostics(_out_ DIAGNOSTICS_DRIVER* driver_diagnostics)
{
    if (driver_diagnostics != NULL)
    {
        APIStrnCpy(driver_diagnostics->driverVersionString,
                   "DummySWVersionString",
                   VERSION_STRING_SIZE);
    }
    return OK;
}
