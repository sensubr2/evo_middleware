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
#include "apihdtv.h"
#include "api_ffs.h"
#include "apidlddg.h"
#include "locator.h"
#include "apidev.h"
#include "pinman.h"
#ifdef FEATURE_BMAIL
#include "bmail.h"
#endif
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
#include "hidef.h"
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
//#include "dlna.h"
//#include "session.h"
#include "data2ird.h"
#include "xtvappengclient.h"
#include "streamstate.h"
#include "xtvreviewbuffer.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#include "xtvpluggabledevice.h"
#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif
#include "frontpanel.h"
#include "dcssprgm.h"
#include "networksearch.h"

//#include "clientdef.h"
#ifdef FEATURE_ENABLE_HEP_SUPPORT
#include "appevent.h"
#endif /*FEATURE_ENABLE_HEP_SUPPORT*/

#include "xtvcontrol.h"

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
#include "stream.h"

/* For Logger */
#include "applog.h"

#include "diagnostics.h"
#include "ucos.h"
#include "vws_test_util.h"
#include "apierror.h"
#include "apiplay.h"
#include "mediaplayer.h"
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "apihmcnwmgr.h"
#endif
#ifdef ENABLE_MOCA_SUPPORT
#include "moca_api.h"
#include "moca.h"
#endif /* ENABLE_MOCA_SUPPORT */

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
#include "qrcode.h"
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

/* This macro will indicate the maximum value of first byte of the string. */
#define DVB_LAST_PRE (0x1F)
#define SHIFT_BYTE (8)
#define HEX_BYTE_LENGTH   (2)

#define EPGE_DBG(X)   printf("[MOCK_ENG]"); printf X; printf("\n");

typedef enum
    _COMPARE_RESULT
    {
        CURRENT_OPTION_BEST,
        CURRENT_OPTION_BETTER,
        PREVIOUS_OPTION_BETTER
    }COMPARE_RESULT;

typedef enum
    _OPTION_SUITABILITY
    {
        SUITABILITY_LEAST           = 0,
        SUITABILITY_NO_SHOWSTOPPER  = 1,
        SUITABILITY_PURCHASABLE     = 2,
        SUITABILITY_AUTHORIZED      = 3,
        /* The best should be sum of the rest   */
        SUITABILITY_BEST            = 6
    }OPTION_SUITABILITY;


typedef struct
    _EVENT_PURCHASE_OPTION_LIST
    {
        BOOLEAN                 is_valid;
        PURCHASE_OPTION_FILTER  filter;
        PURCHASE_OPTION_LIST    purchase_option_list;
    }EVENT_PURCHASE_OPTION_LIST;


static USHORT
    f_option_index_array[MAX_NUM_PURCHASE_OPTIONS] = {0};

static UBYTE f_region_data_block[CARD_PERSONAL_AREA_A_SIZE] = {0};

static PURCHASE_OPTION_LIST
    f_purchase_options_list = {0, NULL, {0}};

static EVENT_PURCHASE_OPTION_LIST
    f_event_purchase_options_list = {FALSE, {0}, {0}};

static UBYTE fti_done = 0; /* to ckeck if fit done or not done.*/

static XBOOL f_is_hdd_format_initiated = XFALSE; /* to ckeck if HDD format is initiated or not*/

static OSQEasyPost_Stub_PushThrough f_OSQEasyPost_Stub_PushThrough_fn = NULL;

static STORAGE_UPNP_DEVICE_SETTINGS g_upnp_settings = {0};

static STORAGE_ADULT_FILTER_SETTINGS g_adult_filter_settings = {0};

static SYSTEM_STATUS f_ENGAPIStreamStateGetPlayPosition_status = XSTATUS_OK;
static XSTATUS       f_ENGAPIStreamStateGetSpeed_status = XSTATUS_OK;
static XDURATION     f_ENGAPIStreamGetRealDuration_duration = 100000L;
static LONG          f_ENGAPIStreamStateGetPlayPosition_position = 0L;
static XSTATUS       f_ENGAPIXTVEIMIsValidXTVProgramID = XSTATUS_OK;
static STATUS        f_ENGAPIDiagnosticsGetCaChipId_status = OK;
static ULONG         f_ENGAPIDiagnosticsGetCaChipId_len = 0u;
static ULONG         f_ENGAPIXtvDiskFullSize = 0L;
static ULONG         f_ENGAPIXtvDiskFreeSize = 0L;
static UBYTE         f_ENGAPIDiagnosticsGetCaChipId_id[128] = {0};
static STREAM_TYPE   f_ENGAPIStreamStateGetCurrentDecoderInfoEx_streamType = STREAM_TYPE_RECORD;
static ULONG         f_ENGAPIStreamStateGetCurrentDecoderLocatorEx_loc_type = LOCATOR_TYPE_DVB_SERVICE;
static RB_STATES     f_XTVREVIEWBUFFER_GetRBSTATE_state = RB_STATE_STARTED;
static BOOLEAN       f_XTVREVIEWBUFFER_IsRBStartAllowed_returnvalue = TRUE;
static REVIEWBUFFER_START_STATE f_XTVREVIEWBUFFER_IsRBStartAllowed_rbError = REVIEWBUFFER_START_STATE_SUCCESS;
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
static UBYTE         f_WIFIGETPOWERMODE_state = WIFI_POWER_MODE_OFF;
static UBYTE         f_WIFIGET_WifiDeviceHandle = INVALID_WIFI_DEVICE_HANDLE;
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
#ifdef FEATURE_AUTO_STANDBY
static PERSISTENT_AUTO_STANDBY_CONTROL g_nvram_auto_standby_settings = {0};
#endif /* FEATURE_AUTO_STANDBY */

static ULONG f_front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
static USHORT f_num_front_end_type = 0;

void Mock_Set_Engine_Api_Return_Value(VWS_MOCK_ENGINE_API_VALUE api, void* value)
{
    if(value)
    {
        switch(api)
        {
            case VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_STATUS:
                f_ENGAPIStreamStateGetPlayPosition_status = *((SYSTEM_STATUS*)value);
                break;
            case VWS_MOCK_ENGAPISTREAMSTATEGETSPEED_STATUS:
                f_ENGAPIStreamStateGetSpeed_status = *((XSTATUS*)value);
                break;
            case VWS_MOCK_ENGAPISTREAMGETREALDURATION_DURATION:
                f_ENGAPIStreamGetRealDuration_duration = *((XDURATION*)value);
                break;
            case VWS_MOCK_ENGAPISTREAMSTATEGETPLAYPOSITION_POSITION:
                f_ENGAPIStreamStateGetPlayPosition_position = *((LONG*)value);
                break;
            case VWS_MOCK_ENGAPIXTVEIMISVALIDXTVPROGRAMID_STATUS:
                f_ENGAPIXTVEIMIsValidXTVProgramID = *((XSTATUS*)value);
                break;
            case VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_STATUS:
                f_ENGAPIDiagnosticsGetCaChipId_status = *((XSTATUS*)value);
                break;
            case VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_NUM_BYTES:
                f_ENGAPIDiagnosticsGetCaChipId_len = *((XSTATUS*)value);
                break;
            case VWS_MOCK_ENGAPIDIAGNOSTICSGETCACHIPID_CHIP_ID:
                if(value){
                    strncpy((char *)f_ENGAPIDiagnosticsGetCaChipId_id,(const char *)value,strlen((const char *) value));
                 }else{
                    memset(f_ENGAPIDiagnosticsGetCaChipId_id,0,225);
                 }
                break;
            case VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERINFOEX_STREAMTYPE:
                f_ENGAPIStreamStateGetCurrentDecoderInfoEx_streamType = *((STREAM_TYPE*)value);
                break;
            case VWS_MOCK_ENGAPISTREAMSTATEGETCURRENTDECODERLOCATOREX_LOC_TYPE:
                f_ENGAPIStreamStateGetCurrentDecoderLocatorEx_loc_type = *((LONG*)value);
                break;
            case VWS_MOCK_XTVREVIEWBUFFER_GETRBSTATE_STATE:
                f_XTVREVIEWBUFFER_GetRBSTATE_state = *((LONG*)value);
                break;
            case VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RETURNVALUE:
                f_XTVREVIEWBUFFER_IsRBStartAllowed_returnvalue = *((BOOLEAN*)value);
                break;
            case VWS_MOCK_XTVREVIEWBUFFER_ISRBSTARTALLOWED_RBERROR:
                f_XTVREVIEWBUFFER_IsRBStartAllowed_rbError = *((REVIEWBUFFER_START_STATE*)value);
                break;
            case VWS_MOCK_XTV_CONTROL_DISKFULLSIZE:
                f_ENGAPIXtvDiskFullSize = *((ULONG*)value);
                break;
            case VWS_MOCK_XTV_CONTROL_DISKFREESIZE:
                f_ENGAPIXtvDiskFreeSize = *((ULONG*)value);
                break;
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
            case VWS_MOCK_ENGAPIWIFIGETPOWERMODE_STATE:
                f_WIFIGETPOWERMODE_state = *((UBYTE*)value);
                break;
            case VWS_MOCK_ENGAPIWIFIGET_WIFIDEVICEHANDLE:
                f_WIFIGET_WifiDeviceHandle = *((UBYTE*)value);
                break;
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
        }
    }
}

void Mock_ReSet_All_Engine_Api_Return_Values()
{
    f_ENGAPIStreamStateGetPlayPosition_status = XSTATUS_OK;
    f_ENGAPIStreamStateGetSpeed_status = XSTATUS_OK;
    f_ENGAPIStreamGetRealDuration_duration = 100000L;
    f_ENGAPIStreamStateGetPlayPosition_position = 0L;
    f_ENGAPIXTVEIMIsValidXTVProgramID = XSTATUS_OK;
    f_ENGAPIDiagnosticsGetCaChipId_status = OK;
    f_ENGAPIDiagnosticsGetCaChipId_len = 0u;
    memset (f_ENGAPIDiagnosticsGetCaChipId_id,0,225);
    f_ENGAPIStreamStateGetCurrentDecoderInfoEx_streamType = STREAM_TYPE_RECORD;
    f_ENGAPIStreamStateGetCurrentDecoderLocatorEx_loc_type = LOCATOR_TYPE_DVB_SERVICE;
    f_XTVREVIEWBUFFER_GetRBSTATE_state = RB_STATE_STARTED;
    f_XTVREVIEWBUFFER_IsRBStartAllowed_returnvalue = TRUE;
    f_XTVREVIEWBUFFER_IsRBStartAllowed_rbError = REVIEWBUFFER_START_STATE_SUCCESS;
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    f_WIFIGETPOWERMODE_state = WIFI_POWER_MODE_OFF;
    f_WIFIGET_WifiDeviceHandle = INVALID_WIFI_DEVICE_HANDLE;
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
}

void registerOSQEasyPost_Stub_PushThrough(OSQEasyPost_Stub_PushThrough * pushThroughFunction)
{
    f_OSQEasyPost_Stub_PushThrough_fn = pushThroughFunction;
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

EIT_SOURCE CLIENT_GetEITSource(void)
{
    EIT_SOURCE source = EIT_SOURCE_BAT;
    #ifdef CLIENT_ENABLE_SI_ACQUISITION_FOR_OTHER_NETWORK
    source = EIT_SOURCE_FLASH;
    #endif
    #ifdef CLIENT_EIT_SOURCE
    source |= CLIENT_EIT_SOURCE;
    #endif
    return source;
}

BOOLEAN  CLIENT_IsSingleSILanguageSupported(void)
{

    BOOLEAN  ret = FALSE;

#ifdef CLIENT_SINGLE_SI_LANGUAGE_SUPPORTED
    ret = CLIENT_SINGLE_SI_LANGUAGE_SUPPORTED;
#endif

    return ret;
}

STATUS CLIENT_GetIvpParentalMappingTable(
                                    _out_ USHORT *ivp_pr_value,
                                    _out_ USHORT *card_pr_value,
                                    _in_out_ USHORT* size)
{
    STATUS status = ERROR;

    if(ivp_pr_value && card_pr_value && size)
    {
        *size = 0;
        status = OK;
    }

    return status;
}

STATUS ENGAPIPurchaseMakeEventPurchaseEx(
    _in_ PURCHASE_MODE purchase_mode, _in_ PURCHASE_OPTION* purchase_option,
    _in_ PURCHASE_AUXILIARY_DATA* aux_data, _in_ BOOLEAN pin_overridden_required)
{
    STATUS status = OK;

    return status;
}

#if 0
static BOOLEAN
    IsValidPurchaseOptionList(
        _in_ EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list)
{
    return (event_purchase_option_list->is_valid);
}

static BOOLEAN
    IsEqualPurchaseOptionFilter(_in_ PURCHASE_OPTION_FILTER* first_filter,
        _in_ PURCHASE_OPTION_FILTER* second_filter)
{
    BOOLEAN is_equal = FALSE;
    printf("IsEqualPurchaseOptionFilter: Input - Filter 1: Best Option = %d, \
                Filter Type = %d \n", first_filter->best_option, first_filter->type);

    printf("IsEqualPurchaseOptionFilter: Input - Filter 2: Best Option = %d, \
                Filter Type = %d \n", second_filter->best_option, second_filter->type);

    if ((first_filter->best_option  == second_filter->best_option) &&
        (first_filter->type         == second_filter->type))
    {
        is_equal = TRUE;
    }
    printf(" IsEqualPurchaseOptionFilter is_equal = %d",is_equal);
    return is_equal;
}

static void
    InitializePurchaseOptionList(
        _in_out_ EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list,
        _in_ LOCATOR* event_locator,
        _in_ PURCHASE_OPTION_FILTER* option_filter,
        _in_ PURCHASE_OPTION_LIST* option_list)
    {
        event_purchase_option_list->filter = *option_filter;
        event_purchase_option_list->is_valid = FALSE;
        option_list->event_locator = *event_locator;
        option_list->index_list = f_option_index_array;
        option_list->size = 0;
        event_purchase_option_list->purchase_option_list = *option_list;

    }

static STATUS
    GetBestOptionByType(_in_ LOCATOR* event_locator, _out_ USHORT* option_index, _in_ USHORT option_type)
    {
        STATUS                  status          = OK;
        USHORT                  entitlement_mask= 0;
        BOOLEAN                 found           = FALSE;
        BOOLEAN                 is_present      = FALSE;
        USHORT                  best_index      = 0;
        USHORT                  purchase_index  = 0;
        USHORT                  request_id      = INVALID_REQUEST_ID;
        USHORT                  slot_idx        = MAX_NUM_OF_REQUESTS;
        COMPARE_RESULT          result          = (COMPARE_RESULT)0;
        PURCHASE_OPTION         best_option     = {0};
        PURCHASE_OPTION         current_option  = {0};
        PURCHASE_OPTION_STATUS  option_status   = PURCHASE_OPTION_STATUS_ERROR;
        PURCHASE_OPTION_FIRST_NEXT  first_next = PURCHASE_OPTION_FIRST;

        DVB_EVENT_REF   event_ref   = {0};

        EPGE_DBG(("GetBestOptionByType: Option Type = %d, Locator Type = %d", \
                    option_type, event_locator->loc_type));

        entitlement_mask = GetEntitlementTypeFromOptionType(option_type);

        EPGE_DBG(("GetBestOptionByType: Entitlement Mask = 0x%x", entitlement_mask));

        if ((event_locator->loc_type == LOCATOR_TYPE_IP_EVENT) ||
            (event_locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT))
        {
            EPGE_DBG(("INPUT: Locator: type = %d, program id = %d, catalog id = %d,"
                        "group program id = %d",
                        event_locator->loc_type,
                        event_locator->loc.ip_evt_loc.programme_id,
                        event_locator->loc.ip_evt_loc.catalogue_id,
                        event_locator->loc.ip_evt_loc.group_programme_id));
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            EPGE_DBG(("GetBestOptionByType: content_identifier [%s]", event_locator->content_identifier));
#endif

            is_present = VIDEOGUARD_IsLocatorPresentInRequestTable(event_locator, &request_id, &slot_idx);
            if (TRUE == is_present)
            {
                VIDEOGUARD_MapRequestIdToEventRef(request_id, &event_ref);
                EPGE_DBG(("GetBestOptionByType: VIDEOGUARD_MapRequestIdToEventRef[%d]", request_id));
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            event_ref = event_locator->loc.evt_ref;
        }

        if (OK == status)
        {
            do
            {
                option_status = GetPurchaseOption(first_next, &event_ref, &current_option);

                if (option_status == PURCHASE_OPTION_STATUS_ERROR)
                {
                    EPGE_ERROR_DBG(("GetBestOptionByType: ERROR in Getting Purchase Option"));
                    break;
                }

                if ((current_option.entitlement_type != CA_ENTITLEMENT_TYPE_NOT_AVAILABLE) &&
                    (entitlement_mask & current_option.entitlement_type))
                {
                    if(found == FALSE)
                    {
                        found            = TRUE;
                        result           = CURRENT_OPTION_BETTER;
                    }
                    else
                    {
                        result = ComparePurchaseOptions(&best_option, &current_option);
                    }

                    if(result == CURRENT_OPTION_BEST)
                    {
                        best_option      = current_option;
                        best_index       = purchase_index;
                        break;
                    }
                    else if(result == CURRENT_OPTION_BETTER)
                    {
                        best_option      = current_option;
                        best_index       = purchase_index;
                    }

                }

                purchase_index++;
                first_next = PURCHASE_OPTION_NEXT;

            } while(option_status == PURCHASE_OPTION_STATUS_CONTINUE);


            if(found == TRUE)
            {
                EPGE_DBG(("GetBestOptionByType. Found Best Option at Index = %d", best_index));
                *option_index = best_index;
            }
            else
            {
                EPGE_ERROR_DBG(("GetBestOptionByType: Unable to find Best Option"));
                status = ERROR;
            }
        }

        EPGE_DBG(("GetBestOptionByType: Return Status = %d", status));
        return status;
    }

static STATUS
    GetBestPurchaseOptions(EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list)
    {
        STATUS  status  = ERROR;
        USHORT  count   = 0;
        USHORT  purchase_index   = 0;

        PURCHASE_OPTION_LIST *option_list   = &(event_purchase_option_list->purchase_option_list);
        LOCATOR* event_locator              = &(option_list->event_locator);
        USHORT type                         = event_purchase_option_list->filter.type;

        EPGE_DBG(("GetBestPurchaseOptions: Input - Type = %d", type));

        if (type == (OPTION_TYPE_REMIND | OPTION_TYPE_RECORD))
        {
            EPGE_DBG(("GetBestPurchaseOptions: Type=(OPTION_TYPE_REMIND|OPTION_TYPE_RECORD). \
                        Getting Best Option of both types one-by-one"));
            status = GetBestOptionByType(event_locator, &purchase_index, OPTION_TYPE_REMIND);

            if (status == OK)
            {
                ((option_list->index_list)[count]) = purchase_index;
                EPGE_DBG(("GetBestPurchaseOptions: Best Option of OPTION_TYPE_REMIND is option \
                            at index = %d, being set at index %d of Best Purchase option List", \
                            purchase_index, count));
                count++;
            }

            status = GetBestOptionByType(event_locator, &purchase_index, OPTION_TYPE_RECORD);
            if (status == OK)
            {
                if ((count > 0) && (option_list->index_list[count-1] != purchase_index))
                {
                    option_list->index_list[count] = purchase_index;
                    EPGE_DBG(("GetBestPurchaseOptions: Best Option of OPTION_TYPE_RECORD is option \
                            at index = %d, being set at index %d of Best Purchase option List", \
                            purchase_index, count));
                    count++;
                }
            }

        }
        else if ((type == OPTION_TYPE_REMIND) || (type == OPTION_TYPE_RECORD) || (type == OPTION_TYPE_ALL))
        {
            status = GetBestOptionByType(event_locator, &purchase_index, type);

            if (status == OK)
            {
                ((option_list->index_list)[count]) = purchase_index;
                EPGE_DBG(("GetBestPurchaseOptions: Best Option of type %d is option \
                            at index = %d, being set at index %d of Best Purchase option List", \
                            type, purchase_index, count));
                count++;
            }
        }

        if (count > 0)
        {
            EPGE_DBG(("GetBestPurchaseOptions: Best Purchase Option List Size = %d", count));
            option_list->size = count;
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("GetBestPurchaseOptions: Best Purchase Option List Size is 0"));
        }

        return status;
    }

static STATUS
    createPurchaseOptionList(_in_out_ EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list)
{

    STATUS                  status          = ERROR;
    PURCHASE_OPTION_FILTER  *option_filter  = NULL;


    option_filter   = &(event_purchase_option_list->filter);

    printf(" createPurchaseOptionList Is best option = %d \n", option_filter->best_option);
    if (option_filter->best_option)
    {
        printf("createPurchaseOptionList: Getting Best Purchase Options \n");
        status = GetBestPurchaseOptions(event_purchase_option_list);
    }
    else
    {
        printf("createPurchaseOptionList: Getting All Purchase Options \n");
        //status = GetAllPurchaseOptions(event_purchase_option_list);
        status = GetBestPurchaseOptions(event_purchase_option_list);
    }

    if(status == OK)
    {
        event_purchase_option_list->is_valid = TRUE;
    }

    printf("createPurchaseOptionList: Return Status = %d", status);
    return status;
}
#endif /* 0 */

STATUS
    ENGAPIPurchaseGetPurchaseOptionList(_in_ LOCATOR* event_locator,
        _in_ PURCHASE_OPTION_FILTER* filter, _out_ PURCHASE_OPTION_LIST* option_list)
{
    STATUS  status      = ERROR;
    BOOLEAN is_valid    = FALSE;
    BOOLEAN is_equal    = FALSE;
    LOCATOR *loc        = NULL ;

    printf("INPUT: Locator: type = %d, event id = %d, service id = %d, TS id = %d, NW id = %d \n \
                      Filter: type = %d, best option = %d \n", \
                      event_locator->loc_type, event_locator->loc.evt_ref.event_id, \
                      event_locator->loc.evt_ref.service_id, event_locator->loc.evt_ref.transport_stream_id,    \
                      event_locator->loc.evt_ref.original_network_id,   \
                      filter->type, filter->best_option);

#if 0
    is_valid = IsValidPurchaseOptionList(&f_event_purchase_options_list);

    printf("Purchase Option List is_valid = %d", is_valid);

    if(is_valid == TRUE)
    {
        loc = &(f_event_purchase_options_list.purchase_option_list.event_locator);
        ENGAPIAppBaseEqualLocator(loc, event_locator, &is_equal);

        printf("Purchase Option List Locator is_equal = %d", is_equal);

        if(is_equal == TRUE)
        {
            is_equal = IsEqualPurchaseOptionFilter(&(f_event_purchase_options_list.filter),
                                                    filter);
            printf("Purchase Option List Filter is_equal = %d \n", is_equal);
        }
    }

    if(is_equal == FALSE)
    {
        InitializePurchaseOptionList(&f_event_purchase_options_list,
                                      event_locator,
                                      filter,
                                      &f_purchase_options_list);
        status = createPurchaseOptionList(&f_event_purchase_options_list);
    }
    else
    {
        printf(" ENGAPIPurchaseGetPurchaseOptionList ::: Purchase Option filter is same as existing filter");
        status = OK;
    }


    if(status == OK)
    {
        *option_list = f_event_purchase_options_list.purchase_option_list;
    }
#endif /* 0 */

    return status;
}

XSTATUS STREAMSTATE_GetCurrentLiveLocator(_out_ LOCATOR *current_live_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (current_live_locator)
    {
        current_live_locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
        current_live_locator->loc.srv_ref.service_id = 500;
        current_live_locator->loc.srv_ref.transport_stream_id = 1;
        current_live_locator->loc.srv_ref.original_network_id = 2;

        xstatus = XSTATUS_OK;
    }

    return xstatus;

}


STATUS
    ENGAPIPurchaseGetPurchaseOption(_in_out_ PURCHASE_OPTION* purchase_option)
{
}

XSTATUS ENGAPIXtvControlGetActualFreeDiskSize(_in_ XTV_DISK_PARTITION_TYPE partion_type, _out_ XULONG* disk_size)
{
    XSTATUS xstatus = XSTATUS_OK;

    return xstatus;
}

XSTATUS
    ENGAPIXtvControlGetDiskSize(_in_ XTV_DISK_PARTITION_TYPE partition_type, _in_ XTV_DISK_USAGE_TYPE usage_type,
        _out_ XULONG *size)
{
    XSTATUS xstatus = XSTATUS_OK;
    switch(usage_type)
    {
        case XTV_DISK_FULL:
        *size =f_ENGAPIXtvDiskFullSize;
        break;
        case XTV_DISK_FREE:
        *size =f_ENGAPIXtvDiskFreeSize;
        break;
    }
    return xstatus;
}

USHORT ENGAPIFavouritesMaxNumOfUsers()
{
    USHORT numUsers = 0;

    numUsers = EPGE_NV_MAX_NUM_USERS;

    return numUsers;
}

/* Gets the maximum available favourite size that can be added in all user*/
USHORT ENGAPIFavouritesMaxNumOfFavServices()
{
    USHORT max_fav_service = EPGE_NV_MAX_FAV_SERVICES;

    return max_fav_service;
}

USHORT ENGAPIFavouritesUserMaxNumOfFavServices()
{
    USHORT maxFavService = 0;

    if (ENGAPIFavouritesMaxNumOfUsers() != 0)
    {
        maxFavService = (USHORT) (ENGAPIFavouritesMaxNumOfFavServices() / ENGAPIFavouritesMaxNumOfUsers());
    }
    return maxFavService;
}

STATUS
    ENGAPISystemGetSoftwareVersionOnAir(UBYTE *version_string)
{

    STATUS status = OK;

    return status;
}

STATUS ENGAPIStorageSetSecondaryPassword(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id, _in_ UBYTE *password,
    _in_ UBYTE password_len)
{

    STATUS status = OK;

    return status;
}

XSTATUS
    ENGAPIStreamStateGetCurrentDecoderLocatorEx(_in_ CONTEXT_ID context_id,
                    _out_ LOCATOR *locator)
{
    locator->loc.srv_ref.service_id             =   500;
    locator->loc.srv_ref.transport_stream_id    =   1;
    locator->loc.srv_ref.original_network_id    =   2;
    locator->loc_type                           = f_ENGAPIStreamStateGetCurrentDecoderLocatorEx_loc_type;

    return XSTATUS_OK;
}

STATUS
    DVBEIM_GetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc)
{
    STATUS status = ERROR;

    if((NULL != srv_loc) && (NULL != event_loc))
    {
        event_loc->loc_type = LOCATOR_TYPE_DVB_EVENT;
        event_loc->loc.evt_ref.service_id             =   500;
        event_loc->loc.evt_ref.transport_stream_id    =   1;
        event_loc->loc.evt_ref.original_network_id    =   2;
        event_loc->loc.evt_ref.event_id             =   	1234;
        status = OK;
    }

    return status;
}

STATUS ENGAPIDvbEimGetCurrentEventInfo(_in_out_ LOCATOR* locator)
{
    STATUS              status          = ERROR;
    LOCATOR             srv_loc         = {0};

    srv_loc.loc.srv_ref.service_id             = locator->loc.srv_ref.service_id;
    srv_loc.loc.srv_ref.transport_stream_id    = locator->loc.srv_ref.transport_stream_id;
    srv_loc.loc.srv_ref.original_network_id    = locator->loc.srv_ref.original_network_id;

    status = DVBEIM_GetCurrentEventLocator(&srv_loc,locator);

    return status;
}

STATUS APPBASE_GetContentIdentifierFromLocator(_in_ LOCATOR* loc, _out_ UBYTE* content_identifier)
{
    strncpy(content_identifier, "LEL:2.1.500.500",EPGE_MAX_LOCATOR_URI_LENGTH);
    content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH]='\0';
    return OK;
}

XSTATUS
    ENGAPIStreamStateGetCurrentDecoderInfo(_out_ XCONNECTION * xconnection,
                                            _out_ STREAM_TYPE * stream_type)
{
    *xconnection = 100;
    *stream_type = f_ENGAPIStreamStateGetCurrentDecoderInfoEx_streamType;

    return XSTATUS_OK;
}

XSTATUS
    ENGAPIStreamStateGetCurrentDecoderInfoEx ( _in_ CONTEXT_ID context_id,
                _out_ XCONNECTION * xconnection, _out_ STREAM_TYPE * stream_type)
{
    *xconnection = 100;
    *stream_type = f_ENGAPIStreamStateGetCurrentDecoderInfoEx_streamType;

    return XSTATUS_OK;
}

XSTATUS
    ENGAPIStreamStateGetPlayPosition(_in_ XCONNECTION xconnection, _out_ LONG *position)
{
    *position = f_ENGAPIStreamStateGetPlayPosition_position;
    return f_ENGAPIStreamStateGetPlayPosition_status;
}

XSTATUS
    ENGAPIStreamStateGetCurrentDecoderStreamState(_in_ CONTEXT_ID context_id,
                            _out_ STREAM_STATE* current_stream_state)

{
    current_stream_state = 1;
    return XSTATUS_OK;
}

XSTATUS ENGAPIStreamStateGetSpeed(_in_ XCONNECTION xconnection, _out_ LONG *speed)
{
    *speed = 500;

    return f_ENGAPIStreamStateGetSpeed_status;
}

STATUS ENGAPISystemGetMuteState(_out_ BOOLEAN *is_mute)
{
    is_mute = 1;

    return OK;
}

STATUS ENGAPIStorageGetAudioVolume(_out_ USHORT *percentage_level)
{
    *percentage_level = 60;

    return OK;
}


STATUS
    ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id)
{
    *context_id = 1;

    return OK;
}

STATUS
    ENGAPITransportStreamGetContextCurrentTuningStatus(_in_ CONTEXT_ID context_id, _out_ TUNING_STATUS* status)
{
    *status = TUNING_STATUS_NOT_LOCKED;
    return OK;
}

STATUS
    ENGAPITransportStreamRegisterSignalLockHandler(_in_ USHORT tuner_id,
        _in_ SignalLockCallback handler)
{
    return OK;
}

STATUS
    ENGAPIVideoguardVerifyPassword(_in_ UBYTE user_id, _in_ UBYTE *password_data,
        _in_ UBYTE password_length)
{
    return OK;
}

BOOLEAN ENGAPIVideoguardOverrideParentalRating(void)
{
    BOOLEAN overriden = TRUE;
    return overriden;
}

STATUS STORAGE_GetParentalRating(_in_ UBYTE user_id, _out_ UBYTE *param_value)
{
    return APICaUserGetParentalRating(user_id, param_value);
}

STATUS STORAGE_SetParentalRating(_in_ UBYTE user_id, _in_ UBYTE param_value)
{
    return APICaUserSetParentalRating(user_id, param_value);
}

STATUS VIDEOGUARD_HandleParentalRatingChange(UBYTE new_rating)
{
    return OK;
}

STATUS ENGAPIStorageSetPassword(_in_ UBYTE user_id, _in_ UBYTE *password, _in_ UBYTE password_length)
{
    return OK;
}

STATUS ENGAPIDiagnosticsGetSTBProperty(_in_ int stb_property,_out_ UBYTE *data,_out_ ULONG *length)
{

    if(PROPERTY_MANUFACTURER_NAME == stb_property )
    {
        memcpy(data,"Dummy_MANU",strlen("Dummy_MANU"));
        *length = strlen("Dummy_MANU");
    }
    else if(PROPERTY_MODEL_NAME == stb_property )
    {
        memcpy(data,"Dummy_MODEL",strlen("Dummy_MODEL"));
        *length = strlen("Dummy_MODEL");
    }
    else
    {
        /* Do Nothing */
    }

    return OK;
}

STATUS ENGAPIDiagnosticsGetHardwareDiagnostics(_out_ DIAGNOSTICS_HARDWARE* hardware_diagnostics)
{
    hardware_diagnostics->serialNumber = 1234;
    hardware_diagnostics->hardwareID = 11;
    hardware_diagnostics->manufacturerID = 22;
    hardware_diagnostics->STBModel = 33;
    hardware_diagnostics->software_version_id_bl2 = 44;
    return OK;
}

STATUS ENGAPIDiagnosticsGetCaChipId(_out_ UBYTE* ca_chip_id,_out_ ULONG* number_of_valid_bytes)
{
    *number_of_valid_bytes = f_ENGAPIDiagnosticsGetCaChipId_len;
    *ca_chip_id = *f_ENGAPIDiagnosticsGetCaChipId_id;
    strncpy((char *)ca_chip_id,(const char *)f_ENGAPIDiagnosticsGetCaChipId_id,strlen((const char *) f_ENGAPIDiagnosticsGetCaChipId_id));

    return f_ENGAPIDiagnosticsGetCaChipId_status;
}

STATUS ENGAPIDiagnosticsGetCaStbId(_out_ UBYTE* ca_stb_id, _out_ ULONG* num_valid_bytes)
{
    *num_valid_bytes = 0;

    return OK;
}

STATUS ENGAPIDiagnosticsGetOriginalReleaseNumber (_out_ ULONG* releaseNum)
{
    *releaseNum = 5678;

    return OK;
}

STATUS
    ENGAPIDiagnosticsGetSoftwareDiagnostics(_out_ DIAGNOSTICS_SOFTWARE* software_diagnostics,
        _in_ DIAGNOSTICS_COMPONENT_TYPE component_id )
{
    software_diagnostics->componentVersionDate = 1111;
    sprintf(software_diagnostics->componentVersionByteArray,"%s","version123");
    return OK;
}


STATUS ENGAPIVideoguardGetCountryAndRegion(_out_ COUNTRY_CODE *country_code, _out_ UBYTE *regionID)
{
    memcpy(country_code->country,"IND",strlen("IND"));

    return OK;
}

STATUS ENGAPIDiagnosticsGetEDIDDiagnostics(_out_ DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    diagnostic_parameter->eedid_diags.hdcp_status = HDCP_OK;
    diagnostic_parameter->eedid_diags.hdmi_coonection_status = HDMI_CONNECTED;
    if (diagnostic_parameter->eedid_diags.model)
        strcpy(diagnostic_parameter->eedid_diags.model, "model_name");


    if (diagnostic_parameter->eedid_diags.manufacturer)
        strcpy(diagnostic_parameter->eedid_diags.manufacturer, "manf");

    return OK;

}

STATUS ENGAPIHIDEFGetActiveResolution(_in_ UBYTE port, _out_ VIDEO_MODE *videomode)
{
    videomode->resolution = DR_PASS_THROUGH;
    return OK;
}

STATUS ENGAPIStorageGetLastTunedChannel(_out_ SERVICE_CHANNEL_NUM *last_tuned_channel)
{

    *last_tuned_channel = 1;
    return OK;
}

STATUS ENGAPIStorageSetLastTunedChannel(_in_ SERVICE_CHANNEL_NUM last_tuned_channel)
{
    return OK;
}

STATUS ENGAPISystemSetSTBOperatingMode(OPERATING_MODES operating_mode)
{
    return OK;
}

STATUS ENGAPISystemGetSTBOpertingMode(OPERATING_MODES *operating_mode)
{
    return OK;
}

void ENGAPISystemResetSTB(void)
{
    return ;
}

STATUS STORAGE_SetHDValuesToCore(PERSISTENT_HD_PORT *persistent_hd_port)
{
    return OK;
}

STATUS ENGAPIStorageSetSubtitlePreference(_in_ SUBTITLE_USER_PREF subt_pref)
{
	return OK;
}

STATUS ENGAPIStorageGetSubtitlePreference(_out_ SUBTITLE_USER_PREF *subt_pref)
{
    return OK;
}

STATUS ENGAPIStorageSetPreferenceLanguage(_in_ LANG_TYPE langType,
                                    _in_ LANG_PREF lang_pref, _out_ ISO639* lang)
{
    return OK;
}

STATUS ENGAPIStorageGetPreferenceLanguage(_in_ LANG_TYPE langType,
                                    _in_ LANG_PREF lang_pref, _out_ ISO639* lang)
{
    return OK;
}

STATUS ENGAPIStorageSetSubtitleTypePreference(_in_ SUBTITLE_TYPE_PREF subt_type_pref)
{
    return OK;
}

STATUS ENGAPIStorageGetSubtitleTypePreference(_out_ SUBTITLE_TYPE_PREF *subt_type_pref)
{
    return OK;
}

XSTATUS  ENGAPIXtvEimIsDownloadEvent(_in_  LOCATOR* xtv_event_loc,
                                            _out_ BOOLEAN* is_download)
{
return XSTATUS_OK;
}


STATUS ENGAPIVideoguardGetCAStatus (_in_ CONTEXT_ID context_id, _in_ VIDEOGUARD_CA_STATUS * ca_status)
{
	return OK;
}

STATUS  ENGAPITransportStreamGetContextTuningStatus(_in_ CONTEXT_ID context_id, _out_ TUNING_STATUS* status)
{

     return OK;
}

XSTATUS    ENGAPIStreamStateGetPausedReason(_in_ CONTEXT_ID context_id, _out_ PLAYBACK_POSITION * reason)
   {
	return XSTATUS_OK;
    }
STATUS  ENGAPIVideoguardGetBouquetID(_out_ USHORT *bouquet_id)
{
    *bouquet_id = 123;
    return OK;
}

BOOLEAN ENGAPIStorageIsSetupDone()
{
    if(!fti_done)
    {
        return FALSE;
    }
    else
    {
        return TRUE;
    }
}

STATUS ENGAPIStorageSetupDone(_in_ BOOLEAN update_setup)
{
    fti_done=update_setup;
    return OK;
}

void TRANSPORTSTREAM_Init()
{
    fti_done=1;
}

OS_EVENT *APP_EV_QUEUE;

XSTATUS
    ENGAPIStreamGetRealDuration (_in_ XCONNECTION xconnection,  _out_ XDURATION *real_duration)
{
    *real_duration = f_ENGAPIStreamGetRealDuration_duration;
    return XSTATUS_OK;
}
STATUS STORAGE_GetVolumeInPercentage(_in_ UBYTE volume_in_db, _out_ UBYTE *percentage_level)
{
return OK;
}
XSTATUS
    ENGAPIXTVEIMIsValidXTVProgramID(_in_ ULONG xtv_program_id)
{
return f_ENGAPIXTVEIMIsValidXTVProgramID;
}
OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
    OS_STATUS status = 0;
    if(f_OSQEasyPost_Stub_PushThrough_fn)
    {
        status = f_OSQEasyPost_Stub_PushThrough_fn(payload, payload_size, pevent, source_id, dest_id, msg_ev);
    }
    return status;
}

XSTATUS ENGAPIStreamGetAudioTrackCount(_out_ USHORT* audio_tracks_count, _in_  XCONNECTION xconn)
{
    XSTATUS xstatus = XSTATUS_OK;
    *audio_tracks_count = 2;

    return xstatus;
}


XSTATUS   ENGAPIStreamSetActiveAudioTrack(_in_ USHORT audio_index, _in_ XCONNECTION xconn)
{
    XSTATUS xstatus = XSTATUS_OK;

    if(audio_index >1)
        xstatus = XSTATUS_ERROR;

    return xstatus;
}

XSTATUS ENGAPIStreamSetActiveSubtitleTrack(_in_ USHORT subtitle_index, _in_ XCONNECTION xconn)
{
    XSTATUS xstatus = XSTATUS_OK;

    if (subtitle_index > 1)
    {
        xstatus = XSTATUS_ERROR;
    }

    return xstatus;
}

STATUS ENGAPIAppbaseAtoi(_in_ UBYTE* string, _out_ ULONG* number)
{
     STATUS              status          = ERROR             ;
     SHORT               negive_flag     = 1                 ;
     USHORT              count           = 0                 ;

     if((string != NULL) && (number != NULL))
     {
         *number = 0;
         switch (string[0])
         {
             case '-':
                 negive_flag = -1;
                 break;
             case '+':
                 negive_flag = 1;
                 break;
         }

         for(count = 0; ((string[count] != '\0') && (string[count] == 0x08)); count++)
         {
             ;
         }

         if(string[count] == '-')
         {
             negive_flag = -1;
             count = count + 1;
         }

         for(; ((string[count] != '\0') && (string[count] != 0x08)); count++)
         {
             *number = 10 * (*number) + (string[count] - '0');
         }

         *number *= negive_flag;
         status = OK;
     }

     return status;
}

void CASM_RunTest(UBYTE *test_name, UBYTE *test_data)
{
    int str_operation_ret_status =0;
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

XSTATUS ENGAPIStreamGetActiveAudioTrack(_out_ USHORT *audio_index, _in_ XCONNECTION xconn)
{
    XSTATUS xstatus = XSTATUS_OK;

    *audio_index = 1;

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

STATUS ENGAPIStorageGetPinControl(_in_ PIN_CONTROL_TYPE pin_type, _out_ PIN_CONTROL* pin_control)
{
    STATUS                  status          = OK;

    if(pin_control)
    {
        pin_control->timeleft = 255;
        pin_control->triesleft = 255;
    }

    return status;
}

STATUS ENGAPIDiagnosticsGetCADiagnostics(_out_ DIAGNOSTICS_CA* ca_diagnostics)
{
    STATUS status                           = OK;

    if(ca_diagnostics)
    {
        ca_diagnostics->cardID = 12345678;
        ca_diagnostics->cardIDCheckdigit = 0;
    }

    return status;
}

ULONG ENGAPIVideoguardGetSubscriberId(void)
{
    return 123456;
}

STATUS ENGAPIVideoguardGetCardAuthorisationStatus(_out_ UBYTE* card_authorised)
{
    if(card_authorised)
    {
        card_authorised = 1;
    }

    return OK;
}

STATUS  ENGAPIVideoguardGetSmartCardPairedStatus(_out_ BOOLEAN *is_paired)
{
    STATUS status = OK;

    if (is_paired)
    {
        *is_paired  = TRUE;
    }

    return status;
}

BOOLEAN ENGAPIVideoguardIsCardActivated(void)
{
    return FALSE;
}

STATUS ENGAPIVideoguardGetCardStatus(UBYTE* card_status)
{
    if(card_status)
        *card_status = 1;

    return OK;
}

STATUS VIDEOGUARD_GetSmartCardID(_out_ ULONG * card_id)
{
    *card_id = 1234;
    return OK;
}

STATUS VIDEOGUARD_GetSmartCardIDCheckDigit(_out_ UBYTE* card_id_checkdigit)
{
    *card_id_checkdigit = 0;
    return OK;
}

STATUS ENGAPIVideoguardGetCARegionData(_in_ UBYTE region_block_index, _out_ UBYTE **region_data)
{
    if(region_data)
    {
        *region_data = f_region_data_block;
    }

    return OK;
}

STATUS ENGAPIDvbEimGetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc)
{
    return OK;
}

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
STATUS ENGAPIStorageSetUpnpDeviceSettings(_in_ STORAGE_UPNP_DEVICE_SETTINGS * upnp_settings)
{
    memcpy(&g_upnp_settings, upnp_settings, sizeof(g_upnp_settings));
    return OK;
}

STATUS ENGAPIStorageGetUpnpDeviceSettings(_out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    g_upnp_settings.is_user_set_friendly_name = TRUE;
    memcpy(upnp_settings, &g_upnp_settings, sizeof(g_upnp_settings));
    return OK;
}
#endif

STATUS STORAGE_API_PutAdultFilterSettings(_in_ STORAGE_ADULT_FILTER_SETTINGS *settings)
{
    memcpy(&g_adult_filter_settings, settings, sizeof(g_adult_filter_settings));
    return OK;
}

STATUS STORAGE_API_GetAdultFilterSettings(_out_ STORAGE_ADULT_FILTER_SETTINGS *settings)
{
    memcpy(settings, &g_adult_filter_settings, sizeof(g_adult_filter_settings));
    return OK;
}

XSTATUS ENGAPIStreamGetSubtitleTrackCount(_out_ USHORT* subtitle_count, _in_ XCONNECTION xconn)
{
    return XSTATUS_OK;
}

XSTATUS ENGAPIStreamGetActiveSubtitleTrack(_out_ USHORT* subtitle_index,
    _in_ XCONNECTION xconn)
{
    return XSTATUS_OK;
}

void ENGAPISystemGetSubtitleDisplayState(_out_ BOOLEAN* state)
{
    return ;
}

XSTATUS
    ENGAPIStreamGetSubtitleTrackProperties(_in_ USHORT subtitle_index,
        _in_  XCONNECTION xconn, _out_ ENGINE_SUBTITLE_PROPERTIES* subt_prop)
{
    return XSTATUS_OK;
}

STATUS ENGAPIAppBaseGetCurrentUTCTimeAsLong(_out_ ULONG *ansi_time)
{
    return OK;
}

RB_STATES XTVREVIEWBUFFER_GetRBSTATE(void)
{
    return f_XTVREVIEWBUFFER_GetRBSTATE_state;
}

BOOLEAN XTVREVIEWBUFFER_IsRBStartAllowed(_out_ REVIEWBUFFER_START_STATE *rbstart_error,
    _out_ XLOCATOR *xlocator)
{
    if(rbstart_error)
    {
        *rbstart_error = f_XTVREVIEWBUFFER_IsRBStartAllowed_rbError;
    }
    return f_XTVREVIEWBUFFER_IsRBStartAllowed_returnvalue;
}

BOOLEAN CLIENT_IsUserProfileEnabled(void)
{
    return FALSE;
}

BOOLEAN ENGAPIWifiIsConnected(void)
{
    return TRUE;
}

WIFI_STATES ENGAPIWifiGetWifiState(void)
{
    return WIFI_STATE_CONNECTED;
}

STATUS ENGAPIWifiGetConnectedAPInfo(_in_ UBYTE device_handle,
    _out_ WIFI_AP *connected_ap_info)
{
    strcpy(connected_ap_info->access_point_name, "access_point");
    return OK;
}

STATUS ENGAPIWifiGetAccessPointInfo(_in_ UBYTE device_handle,
    _in_out_ WIFI_GET_AP_INFO_EX * wifi_ap_info)
{
    wifi_ap_info->ap_info_ex.rx_signal_strength = 225;
    wifi_ap_info->ap_info_ex.encryptions[0].encryption = 0x01;
    wifi_ap_info->ap_info_ex.standards = 0x01;
    return OK;
}

STATUS ENGAPIStorageGetNetworkInfo(_in_ USHORT nvram_index,
                                  _out_ NETWORK_INFO* net_info)
{
   return OK;
}

STATUS ENGAPITransportStreamGetFrontEndTypes(
    _out_ ULONG *front_end_types, _out_ USHORT *num_of_front_end)
{
    int front_end_count = 0;
    FRONTEND_TYPE default_front_end[] = { SATELLITE_FRONTEND,
                                        CABLE_FRONTEND,
                                        IP_FRONTEND,
                                        TERRESTRIAL_FRONTEND,
                                        NWF_FRONTEND};

    *num_of_front_end = MAX_SUPPORTED_FRONT_ENDS;

    for (front_end_count = 0; *num_of_front_end < front_end_count;
         front_end_count++)
    {
        front_end_types[front_end_count] = (ULONG)default_front_end[front_end_count];
    }

    return OK;
}

STATUS ENGAPIStorageGetNetworkConfig(_in_ USHORT nvram_index,
                                     _out_ NETWORK_CONFIG* net_config)
{
    return OK;
}

STATUS  STORAGE_API_SetLNBConfigEx(_in_ USHORT ts_index,
            _in_ LNB_CONFIG_EX *lnb, _in_ USHORT orbital_position,
            _in_ UBYTE west_east_flag, _in_ UBYTE diseqc_port_mapped, USHORT satcr_no)
{
    return OK;
}

STATUS ENGAPIStorageGetLNBMode(_out_ UBYTE* lnb_mode)
{
    *lnb_mode = UNIVERSAL;
    return OK;
}

STATUS ENGAPIStorageSetLNBMode(_in_ UBYTE lnb_mode)
{
    return OK;
}

STATUS ENGAPIStorageSetLNBConfig(_in_ USHORT nvram_index,
                                _in_ LNB_CONFIG_EX *lnb_config)
{
    return OK;
}

STATUS  STORAGE_API_PutNetworkInfo(NVRAM_NETWORK_INFO* entry,
                                     USHORT network_info_index)
{
    return OK;
}

STATUS ENGAPIStorageSetNetworkConfig(_in_ USHORT nvram_index,
                            _in_ NETWORK_CONFIG *net_config)
{
    return OK;
}

STATUS ENGAPIDiagnosticsGetTuningStatus (_in_ FRONTEND_TYPE front_end_type,
                                         _in_ DEVICE_NO tuner_id,
                                        _out_ TUNING_STATUS* tuning_status)
{
    return OK;
}

STATUS ENGAPITransportStreamGetPrimaryFrontEndType(
    _out_ ULONG *front_end_type)
{
    return OK;
}

STATUS
    ENGAPIDiagnosticsGetTunerSignalQuality(_in_ FRONTEND_TYPE front_end_type,
                        _in_ DEVICE_NO tuner_id, _out_ UBYTE *signal_strength,
                       _out_ UBYTE *signal_margin, _out_ uint32_t *bit_error_rate)
{
    return OK;
}

STATUS ENGAPISystemDeleteSTBCache(
        _in_ FEATURE_MASK feature_mask)
{
  STATUS status = OK; /* Should be ERROR after other cases filled */

#ifdef FEATURE_BLINK_BROWSER
  status = ERROR;
  if (feature_mask & FEATURE_MASK_WEBKIT)
  {
     status = OK;
  }
#endif
  /* Let other cases like OTT, Netflix follow here */

  return status;
}

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
STATUS ENGAPIDiagnosticsGetPreIntOTTAppCount(_out_ UBYTE* p_ottapps_count)
{
    if (p_ottapps_count)
    {
        *p_ottapps_count = 1;
    }

    return OK;
}

STATUS ENGAPIDiagnosticsGetPreIntOTTAppInfo(_in_ UBYTE ottapp_index,
                                            _out_ PREINTOTTAPPS_DIAG_INFO* p_ottapp_diag_info)
{
    if (p_ottapp_diag_info)
    {
        strncpy(p_ottapp_diag_info->app_name, "TestApp", ENG_MAX_PREINTOTTAPP_NAME_LENGTH);
        strncpy(p_ottapp_diag_info->app_version, "v1.0_Test", ENG_MAX_PREINTOTTAPP_VERSION_LENGTH);
        strncpy(p_ottapp_diag_info->app_metadata, "TestMetadata", ENG_MAX_PREINTOTTAPP_METADATA_LENGTH);
    }

    return OK;
}

STATUS ENGAPIDiagnosticsGetPreIntOTTAppProvStatus(_in_ UBYTE ottapp_index,
                                            _out_ UBYTE* ottapp_prov_info)
{
    if (ottapp_prov_info)
    {
        strncpy(ottapp_prov_info, "Failed-Module Not Ready-001002", ENG_MAX_SIZE_PROV_STATUS_INFO);
    }

    return OK;
}

STATUS ENGAPIPREINTOTTAPPStartProvision(_in_ UBYTE *prov_app_name)
{
    return OK;
}
#endif

USHORT ENGAPITransportStreamGetClientNetworkConfigListSize()
{
#ifdef CLIENT_MAX_NETWORK_INFO_POINTS
    return CLIENT_MAX_NETWORK_INFO_POINTS;
#else
    return 0;
#endif
}

STATUS ENGAPIStorageGetTotalTransportStream(_out_ USHORT *num_transport_stream)
{
    return OK;
}

STATUS ENGAPITransportStreamGetTSFromIndexSrc (_in_ USHORT ep_index,
    _in_ USHORT source, _in_ ULONG front_end_type,
    _out_ TRANSPORT_STREAM* transport_stream)
{
    return OK;
}

STATUS ENGAPIStorageGetStartupEntryPointIndex (
    _in_ USHORT* entry_point_index, _in_ ULONG front_end_type)
{
    return OK;
}
STATUS  ENGAPITransportStreamTuneToTransportStream (_in_ USHORT tuner_id,
        _in_ TRANSPORT_STREAM* transport_stream)
{
    return OK;
}

STATUS ENGAPIPinManVerify(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
                          _in_ USHORT pin_len, _in_ BOOLEAN can_lock)
{
    return OK;
}

STATUS ENGAPIPinManChangePinWithMasterPin(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
                              _in_ USHORT pin_len)
{
    return OK;
}

STATUS ENGAPIPinManChangePin(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
                              _in_ USHORT pin_len)
{
    return OK;
}
STATUS ENGAPIPinManGetTriesLeft(_in_ GENERIC_PIN_TYPE pin_type, _out_ UBYTE *tries)
{
    return OK;
}

STATUS ENGAPIPinManGetTimeLeft(_in_ GENERIC_PIN_TYPE pin_type, _out_ UBYTE *time_in_mins)
{
    return OK;
}

STATUS ENGAPIPinManIsLocked(_in_ GENERIC_PIN_TYPE pin_type, _out_ BOOLEAN *is_locked)
{
    return OK;
}

/*Method returns the entry_point_type based on imput param front_end_type.*/
ULONG TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType(
    _in_ USHORT entry_point_type)
{
    ULONG front_end_type = INVALID_FRONTEND;

    switch (entry_point_type)
    {
        case SATELLITE_DELIVERY_TAG:
            front_end_type = SATELLITE_FRONTEND;
            break;
        case CABLE_DELIVERY_TAG:
            front_end_type = CABLE_FRONTEND;
            break;
        case TERRESTRIAL_DELIVERY_TAG:
        case T2_TERRESTRIAL_DELIVERY_TAG:
            front_end_type = TERRESTRIAL_FRONTEND;
            break;
        case IP_DELIVERY_TAG:
            front_end_type = IP_FRONTEND;
            break;
         default :
            break;
    }

    return front_end_type;
}

STATUS ENGAPIStorageSetTransportStream (_in_ USHORT nvram_index,
    _in_ TRANSPORT_STREAM* transport_stream)
{
    return OK;
}

STATUS ENGAPIStorageSetStartupEntryPointIndex(
    _in_ USHORT entry_point_index, _in_ ULONG front_end_type)
{
    return OK;
}

STATUS ENGAPIStorageGetTransportStream (_in_ USHORT nvram_index,
    _out_ TRANSPORT_STREAM* transport_stream,
    _in_ ULONG front_end_type)
{
    return OK;
}

STATUS ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(_out_ DIAGNOSTICS_SOFTWARE_DOWNLOAD * download_diagnostics,
    _in_ UBYTE downloadSoftwareID)
{
    return OK;
}

STATUS ENGAPIDiagnosticsGetDriverDiagnostics(_out_ DIAGNOSTICS_DRIVER * driver_diagnostics)
{
    sprintf(driver_diagnostics->driverVersionString,"%s","Driver123");
    return OK;
}

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
UBYTE ENGAPIWifiGetPowerMode(void)
{
    return f_WIFIGETPOWERMODE_state;
}

UBYTE ENGAPIWifiGetWifiDeviceHandle(void)
{
    return f_WIFIGET_WifiDeviceHandle;
}

STATUS ENGAPIWifiConfigureDevice(_in_ UBYTE device_handle,
    _in_ WIFI_INTERFACE_CONFIG * interface_config)
{
    return OK;
}

STATUS ENGAPIWifiSetPowerMode(_in_ UBYTE device_handle, _in_ UBYTE *power_state)
{
    return OK;
}

STATUS ENGAPIWifiStartScan(_in_ UBYTE device_handle, _in_ ULONG scan_time_out)
{
    return OK;
}

STATUS ENGAPIWifiAbortScan(_in_ UBYTE device_handle)
{
    return OK;
}

STATUS ENGAPIWifiConnectToAccessPoint(_in_ UBYTE device_handle,
    _in_ WIFI_CONNECTION_INFO *wifi_connection_info, _in_ UBYTE connection_type)
{
    return OK;
}

STATUS ENGAPIWifiInitiateWpsRegistration(_in_ UBYTE device_handle,
    _in_ WIFI_WPS_REGISTER_INFO * wps_register_info)
{
    return OK;
}

STATUS ENGAPIWifiGetWpsGeneratedPassword(_in_ UBYTE device_handle,
    _out_ UBYTE * device_passwd)
{
    return OK;
}

STATUS ENGAPIWifiGetWpsAPCredentials(_in_ UBYTE device_handle,
    _out_ WIFI_AP_CREDENTIALS *wps_ap_credentials)
{
    return OK;
}

STATUS ENGAPIWifiDisconnectFromAccessPoint(_in_ UBYTE device_handle)
{
    return OK;
}

STATUS ENGAPIWifiCancelWpsRegistration(_in_ UBYTE device_handle)
{
    return OK;
}

STATUS ENGAPIWifiGetPersistentInfo(_out_ WIFI_PERSISTENT_INFO *wifi_persistent_info, _in_ USHORT wifi_info_index)
{
    int dummy_val;
    sscanf("1a:2b:3c:4d:5e:6f", "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%c",
                                        &wifi_persistent_info->mac_address[0],
                                        &wifi_persistent_info->mac_address[1],
                                        &wifi_persistent_info->mac_address[2],
                                        &wifi_persistent_info->mac_address[3],
                                        &wifi_persistent_info->mac_address[4],
                                        &wifi_persistent_info->mac_address[5],
                                        &dummy_val);
    wifi_persistent_info->operating_mode = WIFI_OPERATING_MODE_MANAGED;
    return OK;
}

STATUS ENGAPIGetActiveWifiInfo(_out_ WIFI_PERSISTENT_INFO *wifi_persistent_info)
{
    int dummy_val;
    sscanf("1a:2b:3c:4d:5e:6f", "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%c",
                                        &wifi_persistent_info->mac_address[0],
                                        &wifi_persistent_info->mac_address[1],
                                        &wifi_persistent_info->mac_address[2],
                                        &wifi_persistent_info->mac_address[3],
                                        &wifi_persistent_info->mac_address[4],
                                        &wifi_persistent_info->mac_address[5],
                                        &dummy_val);
    wifi_persistent_info->operating_mode = WIFI_OPERATING_MODE_MANAGED;
    return OK;
}

STATUS ENGAPIWifiSetPersistentInfo(_in_ WIFI_PERSISTENT_INFO *wifi_persistent_info, _in_ USHORT wifi_info_index)
{
    return OK;
}

STATUS ENGAPIWifiGetScanResultCount(_in_ UBYTE device_handle, _out_ ULONG * scan_count)
{
    return OK;
}

STATUS ENGAPIWifiGetScanResult(_in_ UBYTE device_handle, _in_out_ WIFI_SCAN_INFO_EX *wifi_scan_info)
{
    return OK;
}

void ENGAPIWifiRegisterStatusHandler(
    _in_ NotifyWifiStatusCallBack wifiStatusHandler)
{
}

STATUS ENGAPIWifiSetPowerModeAndConnect(_in_ UBYTE power_mode)
{
    return OK;
}

ULONG ENGAPIWifiGetTimeOutValues(_in_ WIFI_TIME_OUT_TYPES time_out_type)
{
    return 0;
}

STATUS ENGAPIWifiResetPersistentInfo(_in_ UBYTE *accesspoint_mac,_out_ BOOLEAN *is_active)
{
    *is_active = TRUE;
    return OK;
}

STATUS ENGAPIDisableAutoSwitch(void)
{
    return OK;
}

STATUS ENGAPIEnableAutoSwitch(void)
{
    return OK;
}

BOOLEAN ENGAPIWifiIsAutoSwitchDisabled(void)
{
    return FALSE;
}

BOOLEAN ENGAPIWifiIsMeshRoamingStatusUpdateInProgress(void)
{
    return FALSE;
}

#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */

STATUS ENGAPIMEDIAPLAYERGetContextInfoList(_out_ MEDIAPLAYER_CONTEXT_INFO *context_info_list,
                                           _out_ USHORT *no_contexts)
{
    context_info_list->context_id = 1;
    context_info_list->is_primary_context = TRUE;
    *no_contexts = 1;
    return OK;
}

#ifdef FEATURE_CMAF_2_0
STATUS ENGAPIMEDIAPLAYERStartPlay(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                  _in_ MEDIAPLAYER_CLIENT_HANDLE client_handle,
                                  _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle,
                                  _out_ MEDIAPLAYER_PLAY_REQUEST *request_state)
#else
STATUS ENGAPIMEDIAPLAYERStartPlay(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                  _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle,
                                  _out_ MEDIAPLAYER_PLAY_REQUEST *request_state)
#endif
{
    *request_state = MEDIAPLAYER_PLAY_REQUEST_RESOURCE_CONFLICT;
    return OK;
}

STATUS ENGAPIMEDIAPLAYERRegisterClient(_in_ char *client_name,
                                       _in_ MEDIAPLAYER_CALLBACK_FUNC callback_fn,
                                       _out_ MEDIAPLAYER_CLIENT_HANDLE *client_handle)
{
    return OK;
}

STATUS ENGAPIStorageGetLNBConfig(_in_ USHORT nvram_index, _out_ LNB_CONFIG_EX* lnb_config_ex)
{
    return OK;
}

XSTATUS ENGAPIXtvControlFormatDiskAsync(_in_ XTV_DISK_PARTITION_TYPE partition_type)
{
    f_is_hdd_format_initiated = XTRUE;
    return XSTATUS_OK;
}

STATUS ENGAPIStorageResetSettingsAsync(void)
{
    return OK;
}

STATUS
    ENGAPIIPGetIPDiagnostics( _in_ DIAGNOSTIC_TYPE diag_info_type,_out_ DIAGNOSTIC_PARAMETER* ipdiagnostics_info,_in_ NW_DEV_TYPE nw_dev_type)
{
    return OK;
}

STATUS ENGAPISystemGetSupportedSATCRDevices(_out_ ULONG *satcr_device_buffer)
{
    satcr_device_buffer[0] = SATCR_DEVICE_1;
    return OK;
}

STATUS ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode(_in_ UBYTE lnb_mode,
_out_ UBYTE *device_id, _out_ UBYTE *satcr_index, _out_ BOOLEAN *is_satcr)
{
    *is_satcr = TRUE;
    return OK;
}

STATUS ENGAPIStorageGetUserbandConfigList(_in_ SATCR_CONFIG* userband_config,
                                          _in_ UBYTE lnb_mode, _in_ USHORT satcr_idx)
{
    return OK;
}

STATUS ENGAPIStorageGetAudioDeviceOutputPref(_in_ DIGITAL_AUDIO_DEVICE audioDeviceType,
    _out_ DIGITAL_AUDIO_FORMAT_PREFERNCE* audioFormatPref)
{
     STATUS status = OK;
     NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings;
     status = STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings,(USHORT)audioDeviceType);
     *audioFormatPref = (DIGITAL_AUDIO_FORMAT_PREFERNCE)dolby_digital_settings.audioOutputPreference;
     return status;
}

/* Sets the audio output preference */
STATUS ENGAPIStorageSetAudioDeviceOutputPref(_in_ DIGITAL_AUDIO_DEVICE audioDeviceType,
    _in_ DIGITAL_AUDIO_FORMAT_PREFERNCE audioFormatPref)
{
    STATUS status = OK;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings;
    dolby_digital_settings.audioOutputPreference = audioFormatPref;
    status = STORAGE_API_PutDolbyDigitalSettings(&dolby_digital_settings,(USHORT)audioDeviceType);
    return status;
}

STATUS ENGAPISystemGetDeviceStatus (_in_ UBYTE device_type, _in_ UBYTE device_id,
                                _in_ UBYTE status_mode, _out_ ULONG *current_status)

{
    STATUS status = ERROR;

    if(device_type == DEVICE_TYPE_HDD && device_id == E_DEVICEMAN_DEVICE_DISK1
        && (status_mode == DEVICE_STATUS_MODE_FAILED_STATE || status_mode ==DEVICE_STATUS_MODE_POWER_STATE))
    {
        *current_status = 1;
        status = OK;
    }

    return status;
}
STATUS ENGAPIDiagnosticsGetTableVersion(_in_ SUB_TABLE_TYPE table_type, LOCATOR *evt_loc, _out_ UBYTE* version_number)
{
    STATUS status = ERROR;

    if(table_type == SUB_TABLE_TYPE_BAT)
    {
        sprintf(version_number,"%s","Bouquet_123");
        status = OK;
    }

    return status;
}

STATUS ENGAPIHIDEFGetSupportedResolution(_in_ UBYTE port, _out_ VIDEO_MODE_EXT * video_mode_ext )
{
    STATUS status = ERROR;

    if((port == HDMI_AV_PORT) && (video_mode_ext != NULL))
    {
        video_mode_ext->video_mode.refresh_rate = RF_PASS_THROUGH;
        video_mode_ext->video_mode.resolution = DR_PASS_THROUGH;
        video_mode_ext->optimal_mode = TRUE;

        status = OK;
    }

    return status;
}

STATUS ENGAPIStorageGetReturnPathConfiguration(_out_ PERSISTENT_RETURNPATH_CONFIG *retpath_config)
{
    STATUS status = OK;

    retpath_config->device_type = 0;
    retpath_config->port_index = 0;

    return status;
}

STATUS ENGAPIStorageSetActiveUserbandConfigList(_in_ UBYTE tuner_id,
    _in_ USERBAND_CONFIG* userband_config, _in_ USHORT satcr_idx)
{
    return OK;
}

STATUS ENGAPIStorageSetUserbandConfigList(_in_ SATCR_CONFIG* userband_config,
                                          _in_ USHORT satcr_idx)
{
    return OK;
}

STATUS ENGAPIStorageSetVideoOutputGroupSettings(_in_ VIDEO_OUTPUT_TYPE video_output_type,
    _in_ PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS video_output_group_settings)
{
    return OK;
}

STATUS ENGAPIStorageGetVideoOutputGroupSettings(_in_ VIDEO_OUTPUT_TYPE video_output_type,
    _out_ PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS *pvideo_output_group_settings)
{
    pvideo_output_group_settings->aspect_ratio = TV_16_9;
    pvideo_output_group_settings->display_format = DISPLAY_FORMAT_FIT_TO_SCREEN;
    return OK;
}

XSTATUS ENGAPIStreamEnableStreams(_in_ XBOOL enabled, _in_ XUSHORT record_reason_code,
                                  _in_ XUSHORT functionality_type)
{
    return XSTATUS_OK;
}

STATUS ENGAPIIPPingRemoteHost(_in_ const BYTE* remote_address,
                         _in_ USHORT  timeout,
                         _in_ USHORT max_retries,
                         _in_ PINGFNCLBK ping_callback_fn,
                         _out_ PING_HANDLE * ping_handle)
{
    *ping_handle = 1;
    return OK;
}

STATUS ENGAPIHIDEFIsDeviceConnected(_in_ UBYTE port, _out_ BOOLEAN *connected)
{
    *connected = TRUE;
    return OK;
}

#ifdef FEATURE_BMAIL
STATUS ENGAPIBmailDeleteBmail(_in_ USHORT BmailID, _in_ BOOLEAN is_lock_required){
    return OK;
}
STATUS ENGAPIBmailGetCurrentBmailStatus(_out_ BMAIL_STATUS_IMPL *bmail_status)
{
    return OK;
}

STATUS ENGAPIBmailGetBmailData(USHORT idx, BMAIL *bmail, APPLICATION_BMAIL_MSG_TEXT *bmail_info){
    return OK;
}

STATUS ENGAPIBmailMarkBmailAsRead(_in_ USHORT BmailID, _in_ BOOLEAN is_lock_required){
    return OK;
}
STATUS ENGAPIBmailGetBmail(_in_out_ BMAIL *bmail) {
    return OK;
}
STATUS  STORAGE_API_GetIpcSwImageInfo(_out_ STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info){
    ipc_image_info[0].manufacture_id = ipc_image_info[0].hardware_id = ipc_image_info[0].model_id = 5;
    return OK;
}
#endif
STATUS ENGAPITransportStreamDisableSignalInformationMonitoring(_in_ ULONG signal_source_mask)
{
    return OK;
}

STATUS ENGAPITransportStreamEnableSignalInformationMonitoring(_in_ ULONG signal_source_mask,
        _in_ SIGNAL_MONITOR_PARAM *signal_monitor_param)
{
    return OK;
}
STATUS ENGAPIFrontPanel_DisplayAlphaNumericString(_in_ USHORT fp_type,
    _in_ USHORT *display_char, USHORT length){
    return OK;
}
STATUS ENGAPIFrontPanel_DisplayCurrentTime(_in_ USHORT fp_type,
    _in_ TIME_FORMAT format){
    return OK;
}
STATUS ENGAPIFrontPanel_DisplayBlank(_in_ USHORT fp_type){
    return OK;
}
STATUS ENGAPIFrontPanel_SetAlignment(_in_ USHORT fp_type,_in_ UBYTE alignment){
    return OK;
}

STATUS ENGAPIStorageGetLocaleControl (_out_ PERSISTENT_LOCALE_CONTROL* localeControl)
{
    return OK;
}

STATUS ENGAPIStorageSetLocaleControl (_in_ PERSISTENT_LOCALE_CONTROL* localeControl)
{
    return OK;
}

STATUS ENGAPIDvbSimGetSITableLoadStatus(_in_ SITableID table_id,
        _out_ BOOLEAN *is_loaded)
{
    *is_loaded = TRUE;
    return OK;
}

#ifdef FEATURE_AUTO_STANDBY
STATUS ENGAPIAutoStandbySetAutoStandbyControl(
                    _in_ PERSISTENT_AUTO_STANDBY_CONTROL *settings)
{
    STATUS status = OK;
    memcpy(&g_nvram_auto_standby_settings, settings, sizeof(g_nvram_auto_standby_settings));
    return status;
}

STATUS ENGAPIAutoStandbyGetAutoStandbyControl(
                    _out_ PERSISTENT_AUTO_STANDBY_CONTROL *settings)
{

    STATUS status = OK;
    memcpy(settings, &g_nvram_auto_standby_settings, sizeof(g_nvram_auto_standby_settings));
    return status;
}
#endif

#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
void APPENGINE_TMS_SendMGWSystemState(const char *prop_name, const char *str)
{
    return;
}
#endif

XBOOL ENGAPIXtvControlIsHDDFormatedInitated(void)
{
    return f_is_hdd_format_initiated;
}

STATUS ENGAPIDiagnosticsGetABRStreamingDiagnostics(_out_ CORE_ABR_DIAGNOSTIC_INFO *abr_diagnostics)
{
    return OK;
}

STATUS ENGAPIStorageSetFrontEndTypes(_in_ ULONG *front_end_types,
    _in_ USHORT num_of_front_end)
{
    int indx = 0;

    memset_s(f_front_end_types,sizeof(ULONG)*MAX_SUPPORTED_FRONT_ENDS, 0x00, sizeof(ULONG)*MAX_SUPPORTED_FRONT_ENDS);

    for(indx; indx<num_of_front_end; indx++)
    {
        f_front_end_types[indx] = front_end_types[indx];
    }

    f_num_front_end_type = num_of_front_end;

    return OK;
}

STATUS ENGAPIBlockedHandleCurrentChannel(_in_ USHORT lcn)
{
    return OK;
}

#ifdef FEATURE_BLUETOOTH
STATUS ENGAPIBluetoothStartScan(_in_ USHORT bluetooth_adapter_id)
{
    return OK;
}

STATUS ENGAPIBluetoothStopScan(_in_ USHORT bluetooth_adapter_id)
{
    return OK;
}

STATUS ENGAPIBluetoothCancelScan(_in_ USHORT bluetooth_adapter_id)
{
    return OK;
}

STATUS ENGAPIBluetoothSetDiscoveryFilter(_in_ USHORT bluetooth_adapter_id, _in_ USHORT discovery_dev_type)
{
    return OK;
}

STATUS ENGAPIBluetoothGetScanningStatus( _in_ USHORT bluetooth_adapter_id,  _out_ ULONG *scanning_status )
{
    return OK;
}

STATUS ENGAPIBluetoothConnectRemoteDevice(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    return OK;
}

STATUS ENGAPIBluetoothDisConnectRemoteDevice(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    return OK;
}

STATUS ENGAPIBluetoothGetNumOfScannedDevices(_in_ USHORT bluetooth_adapter_id, _out_ USHORT * const num_devices)
{
    return OK;
}


STATUS ENGAPIBluetoothGetScannedDeviceInfo(_in_ USHORT bluetooth_adapter_id, _in_ USHORT indx, _out_ BLUETOOTH_SCANNED_DEVICE *scanned_dev)
{
    return OK;
}

STATUS ENGAPIBluetoothPairRemoteDevice(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    return OK;
}

STATUS ENGAPIBluetoothCancelPairing(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    return OK;
}

STATUS ENGAPIBluetoothRemoveRemoteDevice(_in_ USHORT bluetooth_adapter_id, _in_ BLUETOOTH_REMOTE_DEVICE *remote_dev)
{
    return OK;
}

STATUS ENGAPIBluetoothStartBluetoothAdapter(_in_ USHORT bluetooth_adapter_id)
{
    return OK;
}

STATUS ENGAPIBluetoothStopBluetoothAdapter(_in_ USHORT bluetooth_adapter_id)
{
    return OK;
}
STATUS ENGAPIBluetoothGetCurrentRCUSWVersion(_in_ UBYTE *remote_address,_out_ UBYTE *rcu_sw_version)
{
    return OK;
}
#endif

#ifdef FEATURE_WIFI_AP_SUPPORT
STATUS ENGAPIWifiAccessPointGetConfigParams(
    _out_ ENG_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params)
{
    STATUS status = OK;
    sprintf(wifi_ap_config_params->ap_ssid,"%s","TestNetwork");
    sprintf(wifi_ap_config_params->key,"%s","TestNetwork123");
    wifi_ap_config_params->frequency_band = WIFI_FREQUENCY_BAND_2_4GHZ;
    wifi_ap_config_params->ap_channel = 37;
    return status;
}

STATUS ENGAPIWifiAccessPointGetOperatingStatus(
        _out_ WIFI_ACCESS_POINT_OPERATING_STATUS *wifi_ap_operating_status)
{
    STATUS status = OK;
    *wifi_ap_operating_status = 1;
    return status;
}

STATUS ENGAPIWifiAccessPointSetOperatingStatus(
    _in_ WIFI_ACCESS_POINT_OPERATING_STATUS wifi_ap_operating_status)
{
    return OK;
}

STATUS ENGAPIWifiAccessPointSetConfigParams(
    _in_ ENG_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params)
{
    return OK;
}

#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
STATUS ENGAPIHmcNwmgrGetIfaceCarrierStatus(UBYTE * iface_name,HMC_NWMGR_IFACE_OPERATIONAL_STATUS * stat)
{
    STATUS status = OK;
    *stat = 1;
    return status;
}

STATUS ENGAPIStorageSetReturnPathConfiguration(_in_ PERSISTENT_RETURNPATH_CONFIG* retpath_config)
{
    return OK;
}
HMC_NWMGR_STATE ENGAPIHmcNwmgrGetState(void)
{
    STATUS status = HMC_NWMGR_STATE_ONLINE;
    return status;
}
STATUS ENGAPIHmcNwmgrChangeState(HMC_NWMGR_STATE state)
{
    return OK;
}
#endif

STATUS ENGAPIDiagnosticsGetDRMReceptionData(_out_ unsigned int* reception_type, _out_ unsigned int* reception_timedate)
{
    *reception_type = 2; /* VGDRM_DRMA_STATUS_ACTIVATED */
    *reception_timedate = 0;
    return OK;
}
STATUS ENGAPIDiagnosticsGetDRMActivationStatus(_out_ int* activation_status)
{
    *activation_status = 2; /* VGC_DSAM_ACTIVATION_TYPE_TWO_WAY */
    return OK;

}
STATUS ENGAPIDiagnosticsGetDRMDeviceID(_out_ UBYTE* device_id)
{
    *device_id = 0x12345678;
    return OK;
}
STATUS ENGAPIDiagnosticsGetDRMDomainId(_out_ UBYTE *domain_id, _in_out_ USHORT *domain_id_len)
{
    *domain_id = 0x12345678;
    *domain_id_len = 5;
    return OK;
}
ULONG HNSMS_GetMaxHorizontalStreamingSession(void)
{
    return 2;
}
ULONG HNSMS_SessionGetNumberOfActiveStreamingClients()
{
    return 1;
}
ULONG HNSMS_SessionGetNumberOfVerticalSessions(void)
{
    return 1;
}
UBYTE CA_DRM_GetMaxNoOfSACObjectSupported(void)
{
    return 1;
}
STATUS CA_DRM_GetCurrentProximityInfo(UBYTE *no_of_proximity_info, void *p_proximity_info)
{
    return 1;
}

ULONG xuint64_t_div(const ULONG * const a, const ULONG * const b)
{
    return 1;
}

ULONG xuint64_t_mult(const ULONG * const a, const ULONG * const b)
{
    return 1;
}

int xuint64_t_cmp(const ULONG * const a, const ULONG * const b)
{
    return 1;
}

ULONG xuint64_t_add(const ULONG * const a, const ULONG * const b)
{
    return 1;
}
const ULONG u64zero;

#ifdef ENABLE_MOCA_SUPPORT
STATUS ENGAPIMoCAGetDeviceInfo(_out_ MOCA_DEVICE_INFO *dev_info)
{
    return 0;
}

STATUS ENGAPIMoCAGetInterfaceInfo(_out_ MOCA_INTERFACE_INFO *interface_info)
{
    return 0;
}

STATUS ENGAPIMoCAGetNetworkInfo(_out_ MOCA_NETWORK_INFO *network_info)
{
    return 0;
}
#endif /* ENABLE_MOCA_SUPPORT */

BOOLEAN ENGAPIVideoguardIsXtvSupported(void)
{
    return TRUE;
}

STATUS
    ENGAPISystemGetDeviceTemperature (_in_ UBYTE device_type,
                                _in_ UBYTE device_id,
                                _out_ ULONG *current_temperature)
{
    return OK;
}

STATUS ENGAPIDvbSimGetServiceListUpdateStatus(_out_ SERVICE_LIST_UPDATE_INFO *srv_list_update, _in_ ULONG source)
{
    srv_list_update->srv_list_source = SOURCE_HOME_NETWORK;
    srv_list_update->srv_list_status = STATUS_SUCCESS;
    srv_list_update->table_id_mask = (NIT_TABLE_ID_MASK | BAT_TABLE_ID_MASK);

    return OK;
}

#ifdef ENABLE_DRM_SUPPORT
STATUS ENGAPIDiagnosticsGetDRMDiagnostics( _out_ CADRM_DIAGNOSTIC_PARAMETER* diagnostic)
{
    diagnostic->sgw_sac_info->sac_error_type = VGDRM_SAC_STATUS_OK;
    return OK;
}
#endif

XSTATUS ENGAPIXtvEimGetXTVEventRecordTimeInfo(_in_ LOCATOR *event_locator,_out_ XTV_EVENT_RECORD_TIME_INFO *record_time_info)
{
    record_time_info->xtv_event_record_start_time = 0U;
    record_time_info->xtv_event_record_duration = 0U;
    return XSTATUS_OK;
}

int hfecm_base64_decode(UBYTE *out, const UBYTE *in, int out_size)
{
    return 0;
}

STATUS ENGAPISystemSetMuteState(_in_ BOOLEAN is_mute, _in_ BOOLEAN reset)
{
    return OK;
}

STATUS ENGAPIStorageSetAudioVolume(_in_ USHORT  volume, _in_ BOOLEAN force_unmute)
{
    return OK;
}

STATUS ENGAPITransportStreamEnableSignalQualityExMonitoring(_in_ USHORT tuner_id,
        _in_ BOOLEAN enable)
{
    return OK;
}

STATUS ENGAPIPluggableDeviceGetMassStorageDeviceStatus(_out_ STORAGE_DEVICE_STATUS *device_status)
{
    *device_status = STORAGE_DEVICE_ACTIVATED;
    return OK;
}

STATUS ENGAPIStorageGetFrontEndTypes(_out_ ULONG *front_end_types,
    _out_ USHORT *num_of_front_end)
{
    int indx = 0;

    for(indx = 0; indx < f_num_front_end_type; indx++)
    {
        front_end_types[indx] = f_front_end_types[indx];
    }

    *num_of_front_end = f_num_front_end_type;

    return OK;
}

STATUS ENGAPITransportStreamGetActiveDeliveryDescriptor(_out_ DELIVERY_DESC *del_desc)
{
    STATUS status = ERROR;

    if(del_desc != NULL)
    {
        del_desc->tag = IP_DELIVERY_TAG;

        status = OK;
    }

    return status;
}

#ifdef FEATURE_ACCOUNT_BALANCE
STATUS ENGAPIVideoguardGetAccountBalanceInfo(_out_ ACCOUNT_BALANCE_INFO *account_balance_info)
{
    account_balance_info->balance_generation_date = 201912;
    account_balance_info->daily_burn_rate = 20;
    account_balance_info->monthly_rent = 200;
    account_balance_info->next_recharge_date = 201910;
    account_balance_info->original_balance = 300;
    account_balance_info->previous_recharge_amount = 200;
    account_balance_info->previous_recharge_date = 201920;
    account_balance_info->current_balance = 200;
    return OK;
}
#endif /* FEATURE_ACCOUNT_BALANCE */

XSTATUS XTVPLUGGABLEDEVICE_RemoveStorageDevice(void)
{
    return OK;
}

STATUS ENGAPIVideoguardGetSubscriptionExpiryInfo(_out_ SUBSCRIPTION_EXPIRATION_INFO *subscription_expiration_info)
{
    subscription_expiration_info->threshold_type = 4;
    subscription_expiration_info->days_remaining = 3;
    subscription_expiration_info->min_recharge_amount = 100;
    return OK;
}

STATUS ENGAPIStorageGetBookedProgramAlertTime( _out_ USHORT* booked_program_alert_time)
{
    *booked_program_alert_time = 10;
    return OK;
}

STATUS ENGAPIStorageSetBookedProgramAlertTime( _in_ USHORT booked_program_alert_time)
{
    return OK;
}

STATUS ENGAPIDCSSStartReProgramming(void)
{
    return OK;
}

STATUS ENGAPIDCSSStopReProgramming(void)
{
    return OK;
}

STATUS ENGAPIDCSSStartTSScan(void)
{
    return OK;
}

STATUS ENGAPINetworkSearchStopSearch(void)
{
    return OK;
}

STATUS ENGAPIStorageSetVideoControl(_in_ PERSISTENT_VIDEO_CONTROL* video_control)
{
    return OK;
}

STATUS ENGAPIStorageGetVideoControl(_out_ PERSISTENT_VIDEO_CONTROL* video_control)
{
    video_control->commitMask = COMMIT_TV_TYPE_MASK;
    video_control->tv_type = REF_TV_TYPE_HD;

    return OK;
}

STATUS ENGAPINetworkSearchStartScan(_in_ NETWORK_SEARCH_PARAM *nw_search_param,
    _in_ NETWORK_INFO *network_information, _in_ BOOLEAN flush, _in_ USHORT configured_size)
{
    return OK;
}


STATUS ENGAPITransportStreamGetFilteredTransportStreamListSize(
    _in_ TRANSPORT_STREAM_FILTER *ts_filter_params, _out_ USHORT *size)
{
    STATUS status = ERROR;

    if(size != NULL)
    {
        *size = 0U;
        status = OK;
    }

    return status;
}

STATUS ENGAPITransportStreamGetFilteredTransportStream(_in_ USHORT ep_index,
    _in_ TRANSPORT_STREAM_FILTER *ts_filter_params, _out_ TRANSPORT_STREAM* transport_stream)
{
    STATUS status = ERROR;

    if((ts_filter_params != NULL) && (transport_stream != NULL))
    {
        status = OK;
    }

    return status;
}

STATUS ENGAPIVideoGuardGetCustomerInfo(_out_ UBYTE *customer_id, _out_ UBYTE *rtn_string)
{
    STATUS status = ERROR;

    if ((NULL != customer_id) && (NULL != rtn_string))
    {
        status = OK;
    }
    return status;
}

STATUS ENGAPISystemGetCurrentRCUBatteryStatus(_in_ UBYTE *current_rcu_battery_status)
{
    STATUS status = ERROR;

    if (NULL != current_rcu_battery_status)
    {
        *current_rcu_battery_status = RCU_BATTERY_STATE_FULL;
        status = OK;
    }
    return status;
}

STATUS ENGAPISystemSnoozeLowBatteryStatusReminder(void)
{
    return OK;
}

STATUS
    ENGAPIVideoguardReadCaPersonalProperty(
            _in_ CA_PERSONAL_PROPERTY property_type, _out_ UBYTE *property_value)
{
    return OK;
}

STATUS ENGAPIStorageGetTotalNetworkInfo(_out_ USHORT *num_of_network_info,
    _in_ USHORT nw_info_type)
{
    return OK;
}

STATUS
ENGAPIVideoguardInitiateCACallback(
                                   _in_ ULONG report_type, _in_ void* call_back_data,
                                   _out_ USHORT *casm_status)
{
    *casm_status = OK;
    return OK;
}

STATUS
ENGAPIRequestQRCode(_in_ USHORT request_type, _in_ UBYTE* data, _in_ USHORT data_length)
{
    return OK;
}

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE

STATUS ENGAPIDeleteQRCode(_in_ UBYTE* uri_info, _in_ USHORT uri_length)
{
    return OK;
}

STATUS ENGAPIRequestQRCodeEx(_in_ QRCODE_REQUEST_PARAM *qr_code_req_param)
{
    return OK;
}

#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

STATUS ENGAPISystemProcessFactoryReset(void)
{
    return OK;
}

STATUS ENGAPISystemGetFrontEndConfiguration( _in_out_ FRONTEND_CONFIGURATION *frontend_config )
{
    return OK;
}

STATUS  ENGAPISystemSetFrontEndConfiguration( _in_ FRONTEND_CONFIGURATION *frontend_config,
    _out_ FRONTEND_CONFIG_STATUS *error_status )
{
    return OK;
}

STATUS ENGAPIStorageSetSwitchModes(_in_ USHORT *switch_mode)
{
    return OK;
}

STATUS ENGAPIStorageGetSwitchModes(_out_ USHORT* switch_mode)
{
    return OK;
}

STATUS ENGAPIWifiUpdateAPSettings( _in_ WIFI_AP_SETTINGS_INFO *wifi_ap_info)
{
    return OK;
}

STATUS ENGAPIStorageGetSatCrUBConfigSet(_out_ UBYTE* satcr_ub_config_set)
{
    return OK;
}

STATUS ENGAPIStorageSetSatCrUBConfigSet(_in_ UBYTE satcr_ub_config_set)
{
    return OK;
}

STATUS STORAGE_GetFrontEndConfiguration( _in_out_ NVRAM_FRONTEND_CONFIGURATION *nv_config )
{
    return OK;
}


STATUS ENGAPIProfileUpdateAvatarImage(_in_ USHORT user_id, _in_ UBYTE *avatar_url)
{
    return OK;
}

STATUS ENGAPIStorageGetUser (_in_ USHORT nvram_index, _out_ USER* user)
{
    return OK;
}

