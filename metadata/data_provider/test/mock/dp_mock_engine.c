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
//#include "dlna.h"
//#include "session.h"
#include "data2ird.h"
#include "xtvappengclient.h"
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

/* For Logger */
#include "applog.h"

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

static PURCHASE_OPTION_LIST
    f_purchase_options_list = {0, NULL, {0}};

static EVENT_PURCHASE_OPTION_LIST
    f_event_purchase_options_list = {FALSE, {0}, {0}};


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
	locator->loc_type                           = 	LOCATOR_TYPE_DVB_SERVICE;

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

STATUS APPBASE_GetContentIdentifierFromLocator(_in_ LOCATOR* loc, _out_ UBYTE* content_identifier)
{
	strcpy(content_identifier, "LEL:2.1.500.500");
    return OK;
}

XSTATUS
    ENGAPIStreamStateGetCurrentDecoderInfoEx ( _in_ CONTEXT_ID context_id,
                _out_ XCONNECTION * xconnection, _out_ STREAM_TYPE * stream_type)
{
	*xconnection = 100;
	stream_type = 1;

	return XSTATUS_OK;
}

XSTATUS
    ENGAPIStreamStateGetPlayPosition(_in_ XCONNECTION xconnection, _out_ LONG *position)
{
	*position = 300;
	return XSTATUS_OK;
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

	return XSTATUS_OK;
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

STATUS
    APPBASE_Itoa(_in_ ULONG number, _out_ UBYTE *buf, _in_ UBYTE base)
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

/* ST compiler does not support atoi() function */
STATUS
    APPBASE_Atoi(_in_ UBYTE* string, _out_ ULONG* number)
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


STATUS ENGAPIAppBaseGetCurrentUTCTimeAsLong(_out_ ULONG *ansi_time)
{
    return OK;
}

BOOLEAN CLIENT_IsUserProfileEnabled(void)
{
    return FALSE;
}

BOOLEAN APPBASE_CheckUTF8StringPresent(_in_ UBYTE *string)
{
    return FALSE;
}

BOOLEAN APPBASE_FindUTF8StringPresent(_in_ UBYTE *string, _out_ USHORT *valid_str_len)
{
    return FALSE;
}

STATUS ENGAPIEPGADSGetAdAsset(_in_ USHORT zone_id,_out_ EPG_AD_ASSET_INFO* epg_ad_asset)
{
    STATUS status = OK;

    return status;
}

STATUS ENGAPIEPGADSGetAdAssetList(_in_ USHORT zone_id,_out_ EPG_AD_ASSET_LIST* epg_ad_asset_list) 
{
    STATUS status = OK;

    return status;
}

ULONG ENGAPIEPGADSGetNumOfAdAssets(_in_ USHORT zone_id)
{
    ULONG assets = 0;

    return assets;
}

STATUS ENGAPIEPGADSGetAdAssetByAssetID(_in_ USHORT asset_id,_out_ EPG_AD_ASSET_INFO* epg_ad_asset)
{
    STATUS status = OK;

    return status;
}

