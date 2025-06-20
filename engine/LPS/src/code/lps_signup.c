/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_signup.c
 *  \brief LPS signup of recursive booked events
 *
 *  This module is responsible for handling signup events
 *
 *  \see lpsapi_signup.h
 *  \see lps_signup.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include <time.h>
#include "stdio.h"
#include "string.h"

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"
#include "xt_t048.h"


/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_PPVR_SUPPORT
#include "system_common.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#endif /* FEATURE_PPVR_SUPPORT */

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_series.h"
#include "lpsapi_manrec.h"
#include "lpsapi_event.h"
#include "lpsapi_init.h"
#include "lpsapi_list.h"
#include "lpsapi_util.h"


#include "lps_util.h"
#include "lps_init.h"
#ifdef FEATURE_PPVR_SUPPORT
#include "lps_dp_xctlgser.h"
#else
#include "lps_xctlgser.h"
#endif
#include "lps_dvbeim.h"
#include "lps_event.h"
#include "lps_manrec.h"
#include "lps_signup.h"
#include "lps_xpush.h"
#include "lps_service.h"
#include "lps_debug.h"
#ifdef FEATURE_PPVR_SUPPORT
#include "lps_dp.h"
#include "lps_dp_filters.h"
#include "dp_api.h"
#include "dp_xtvutil.h"
#include "db_util.h"
#endif /* FEATURE_PPVR_SUPPORT */

/* Db related headers */
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_query.h"
#include "dp_db_planner.h"
#include "pvr_db.h"
#include "pvr_prepared_query.h"
#endif

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
/* Standard Delimters values */
#define START_OF_SERIES_NAME_CHAR      0x8C
#define START_OF_CHAPTER_NUMBER_CHAR   0x8D
#define START_OF_EPISODE_NAME_CHAR     0x8E

/* Standard Delimters values in Unicode */
#define START_OF_UNICODE_SERIES_NAME_CHAR       0xE08C
#define START_OF_UNICODE_CHAPTER_NUMBER_CHAR    0xE08D
#define START_OF_UNICODE_EPISODE_NAME_CHAR      0xE08E

/*Language prefix length*/
#define DEFAULT_LANGUAGE_PREFIX_LENGTH      (1)

/*Extended 8859 language prefix length*/
/*8859 extended uses a 16 bit value after the DVB prefix to indicate the table,
    so tolal language prefix length becomes 3 bytes.
    Ref : http://czyborra.com/charsets/iso8859.html */
#define DVB_8859_EXT_PRE_LANGUAGE_PREFIX_LENGTH     (3)

#define MAKE_UNICODE( page, character ) (XUSHORT)((((XUCHAR)page)<<8) | ((XUCHAR)character))
#define UNICODE_CHAR_LENGTH     (2)
#define MAX_POSSIBLE_CHARS_IN_ULONG (10) /* 4294967295 */
#define MAX_DELIMITER_SIZE      (4)

#define RECURRING_PRIORITY_RANGE    0x10000000
#define MIN_RECURRING_PRIORITY      0xb0000000


#define CRID_SERIES_START   "CRID:///SERIES/"
#define CRID_XPUSH_START    "CRID:///PUSH/"

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/
#ifdef FEATURE_PPVR_SUPPORT
/* As DP requires to read all number properties in LONG format, temporary structure
 * used intermittently to do the conversion
 */
typedef struct SignupNonLongNumberProps
{
    ULONG disk_storing_type;
    ULONG number_of_push_recordings;
    ULONG max_parental_rating;
}SIGNUP_NON_LONG_NUMBER_PROPS;
#endif
/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
/* Global cache having series delimiters  */
static SERIES_DELIMITERS f_utf8_delimiters;

#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
/* Handle to display the list with expired bookings also */
/* [Danger] Have to filter sort it whenever it is being used */
static XSIGNUP_LIST_HANDLE  f_non_exp_xsignup_list_handle = 0;
#endif

/* Non standard delimiter string values */
static XUCHAR f_series_name_start_delimiter[] = {"%8C"};
static XUCHAR f_chapter_num_start_delimiter[] = {"%8D"};
static XUCHAR f_event_name_start_delimiter[] = {"%8E"};
/* Cache the group locator which is in the process of deletion */
static LOCATOR f_group_locator_in_cancel = {0};
/*******************************************************************************************
                                GLOBAL DATATYPES
 *****************************************************************************************/

/*
    Cached sign up list handle, which will be initialize during LPSSIGNUP_Init() call.
    It will be used to retrieve the series information and other series related operations.
*/
XSIGNUP_LIST_HANDLE f_prioritizer_xsignup_list_handle = 0;

/* To check whether the signup data base is ready or not. Engine will not allow any signup related request if it is
in W_XSIGNUP_NOT_READY_YET state */
XSTATUS f_signup_db_ready_state        = XSIGNUP_READY_ACTION_PENDING;

/*******************************************************************************************
                                STATIC FUNCTIONS DECLARATION
 *****************************************************************************************/

static XSTATUS
    BestEventFilterFunc(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                            _in_  XSIGNUP_HANDLE signup_handle,
                            _in_  XRESOLVE_INFO *info,
                            _in_  XPROGRAM_ID prog_id,
                            _in_  XBOOL *continue_array,
                            _in_  XULONG array_size,
                            _out_ XULONG *pBestEventIndex);

static XSTATUS
    CreateCrid(XPUSH_CRID *crid, ULONG group_id, XTV_COLLECTION_TYPE collection_type);

static XSTATUS
    OpenSignupHandle(void);

#ifndef FEATURE_PPVR_SUPPORT
static XSTATUS FilterSignupListHandleBySortType(_in_ XSIGNUP_LIST_HANDLE  xsignup_list_handle,
                        _in_ XSIGNUP_SORT_FUNC_TYPE sort_type, _in_ XTV_COLLECTION_TYPE collection_type);

static STATUS  GetXsignupSortTypeFromAppSignupSortType(_in_ XTV_COLLECTION_SORT_TYPE sort_type,
                                 _out_ XSIGNUP_SORT_FUNC_TYPE *xsort_type);
#endif

static XBOOL MatchCompleteDelimiter(XUCHAR* event_name_string, XUCHAR* delimiter, XBOOL is_unicode, XUSHORT delim_length);

static XUSHORT  GetDelimiterLength(XUCHAR* string_delimiter, XBOOL is_three_byte_delim, XBOOL is_unicode);

/*to check the delimiter type*/
static XBOOL CheckDelimiterType(XUCHAR* event_name_string, XBOOL is_unicode, XBOOL* is_three_byte_delim);

static XSTATUS ExtractSignupEventName(XUCHAR *event_name_string, XUSHORT event_name_index,  XUCHAR *event_name, XBOOL is_unicode);

static XSTATUS ExtractSignupEventChapterNumber(XUCHAR *event_name_string, XUSHORT event_name_index, XUCHAR *chapter_num, XBOOL is_unicode);

/*To extract sries name.*/
static XSTATUS ExtractSignupGroupName(XUCHAR *event_name_string, XUSHORT event_name_index, XUCHAR *series_name, XBOOL is_unicode, XBOOL copy_default_group_name);

static ULONG GetUTF8CharAndLength(_in_ XUCHAR* string, _out_ XUSHORT *delim_length);

static ULONG GetUTF8CharsAndLength(_in_ XUCHAR* string,
                    _in_ USHORT num_of_bytes, _out_ XUSHORT *delim_length);

/*To extract sries/group name from UTF 8 encoded string.*/
static XSTATUS ExtractSignupGroupNameFromUTF8(_in_ XUCHAR *event_name_string,
                                      _in_out_ XUSHORT event_name_index, _out_ XUCHAR *series_name, _out_ BOOLEAN  * is_group_name_signaled );

/*To extract chapter number from UTF 8 encoded string.*/
static XSTATUS ExtractSignupChapterNumberFromUTF8(_in_ XUCHAR *event_name_string,
                                      _in_out_ XUSHORT event_name_index, _out_ XUCHAR *chapter_number);

/*To extract episode name from UTF 8 encoded string.*/
static XSTATUS ExtractSignupEpisodeNameFromUTF8(_in_ XUCHAR *event_name_string,
                                     _in_out_ XUSHORT event_name_index, _out_ XUCHAR *episode_name);

static void CopyUTF8Char(_in_  XUCHAR  *input_string,
                         _in_  XUSHORT  length,
                         _out_ XUCHAR  *output_string,
                         _out_ XUSHORT *str_index,
                         _out_ XUSHORT *event_name_index);

static BOOLEAN SkipGroupNameDelimiter(_in_ XUCHAR *event_name_string,
        _in_ ULONG group_name_delimiter, _in_out_ XUSHORT *event_name_index);

static BOOLEAN CheckAndMoveUntilDelimiterFound(_in_ XUCHAR *event_name_string,
        _in_ ULONG delimiter, _out_ XUSHORT *event_name_index);

static void ConvertDelimiterToUTF8(_in_ ULONG input_delimiter, _out_ ULONG *out_delimiter);

static XBOOL IsLanguagePrefix(_in_ XUCHAR first_char, _out_ XBOOL* is_unicode, _out_ USHORT* lang_pref_len, _out_  XBOOL *is_utf8);

static void CheckGroupNameSignaling(_in_ XUCHAR* event_name_string,
                                   _out_ XBOOL *is_used);

static XSTATUS GetGroupNameFromSignup(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_tpe, _out_ XSTRING series_name);

#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
static BOOLEAN IsInteractiveXpushService(_in_ LOCATOR* locator);
#endif /*FEATURE_XPUSH*/

static STATUS ExtractGroupIdAndCollectionTypeFromCrid(_in_ XPUSH_CRID *crid,
                                                       _out_ ULONG *group_id,
                                                       _out_ XTV_COLLECTION_TYPE *collection_type);

static XSTATUS FindActiveSignupsFromSignupList(_in_ XTV_COLLECTION_TYPE collection_type,
                                                        _out_ XULONG *num_active_signup);

static XBOOL GetSeriesNameStartDelimiter(_in_ XUCHAR *event_name_string,
                                         _in_ XBOOL is_unicode,
                                         _out_ SERIES_DELIMITERS *delimiters,
                                         _out_ XBOOL *is_client_provided_delimiters,
                                         _out_ XUSHORT *delim_length,
                                         _in_out_ XUSHORT *event_name_index,
                                         _out_ XBOOL *is_three_byte_delim);

static XSTATUS UpdatePrefIdBuffer(_in_ LOCATOR *locator, XSIGNUP_LIST_HANDLE xsignup_list_handle,
    _in_ XULONG pref_type, _out_ XCHAR *pref_id_buffer);

#ifdef FEATURE_PPVR_SUPPORT
static XSTATUS LPSDP_XSignupCreateSeriesProperties(_in_ LOCATOR *locator, _out_ XTV_SIGNUP_PROP *signup_prop);
#endif /* FEATURE_PPVR_SUPPORT */

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static XSTATUS SetDeleteActionForSeriesTranscodeDeletion(
                        _in_ ULONG trans_signup_id,
                        _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option);
#endif

/*******************************************************************************************
                             FUNCTIONS EXPOSED TO EPGENGINE
 *****************************************************************************************/
XSTATUS LPS_API_XSignupCreateSignupProperties(_in_ LOCATOR *locator, _out_ XTV_SIGNUP_PROP *signup_prop)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
#ifndef FEATURE_PPVR_SUPPORT
    CRID_INFO       crid_info       = {0};
    XCATHANDLE      cat_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle     = XPROGHANDLE_ILLEGAL;
    XUSHORT         length          = 0;
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    PRIMETIME_CONFIGURATION primetime_config = {0};
    STATUS                  status = ERROR;
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

    if(NULL == signup_prop)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupCreateSignupProperties", "Entry"));
    LPS_MUTEX_LOCK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCreateSignupProperties: ",
        "signup_prop->collection_type=%d",signup_prop->collection_type));
    switch(signup_prop->collection_type)
    {
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        case XTV_COLLECTION_TYPE_CSER:
        {
            signup_prop->signup_prop_type           = F_XBOOKING_TYPE_CSER ; //F_XBOOKING_TYPE_EXPLICIT;
            signup_prop->disk_quota_type            = XQUOTA_ID_USER;
            signup_prop->deletion_action            = E_XSIGNUP_DELETION_ACTION_BOOKED;
            signup_prop->booking_deletion_criteria  = F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED;
            signup_prop->signup_visibility_flag     = F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER;
            signup_prop->planner_visibility_flag    = E_XPLANNER_VISIBILITY_NONE;
            signup_prop->booking_play_flag          = F_XPLANNER_FLAGS_CSER ; /*F_XPLANNER_FLAGS_ON_DEMAND_PLANNER; */ // prevents lisintg of PRIME bookings in PLANNER
            signup_prop->booking_strategy           = F_XBOOKING_STRATEGY_RECORD;
            signup_prop->num_content                = MAX_NUM_CONTENT_ALL;
            signup_prop->dont_book_critereia        = F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS;
            signup_prop->signup_priority            = MIN_RECURRING_PRIORITY;
            signup_prop->collection_exp_date        = 0;

            /* Get the start and end guard time set for all kind of booking */
            XSETUP_GetStartRecordGuardTime((XDURATION *)&(signup_prop->start_extension));
            XSETUP_GetEndRecordGuardTime((XDURATION *)&(signup_prop->end_extension));

            /* Get primetime default config */
            status = CLIENT_GetPrimeTimeDefaultConfiguration(&primetime_config);
            if(OK == status)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCreateSignupProperties",
                                                "caculating Max. guardtime based on PT default config."));

                /* Maximum guardtime duration is decided using default primetime configuration */
                if(primetime_config.start_guard_duration < signup_prop->start_extension)
                {
                    signup_prop->start_extension = (XLONG)primetime_config.start_guard_duration;
                }
                if(primetime_config.end_guard_duration < signup_prop->end_extension)
                {
                    signup_prop->end_extension = (XLONG)primetime_config.start_guard_duration;
                }
            }

            xstatus                                 = XSTATUS_OK;
        }
            break;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

        case XTV_COLLECTION_TYPE_SERIES:
            if (NULL != locator)
            {
                signup_prop->signup_prop_type           = (F_XBOOKING_TYPE_SERIES | F_XBOOKING_TYPE_RECURRING);
                signup_prop->disk_quota_type            = XQUOTA_ID_USER;
                signup_prop->deletion_action            = E_XSIGNUP_DELETION_ACTION_BOOKED;
                signup_prop->booking_deletion_criteria  = F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED;
                signup_prop->signup_visibility_flag     = F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER;
                signup_prop->planner_visibility_flag    = E_XPLANNER_VISIBILITY_NONE;
                signup_prop->booking_play_flag          = F_XPLANNER_FLAGS_PLANNER;
                signup_prop->booking_strategy           = F_XBOOKING_STRATEGY_RECORD;
                signup_prop->num_content                = MAX_NUM_CONTENT_ALL;
                signup_prop->dont_book_critereia        = F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS;

#ifdef FEATURE_PPVR_SUPPORT
                xstatus = LPSDP_XSignupCreateSeriesProperties(locator, signup_prop);
#else
                cat_handle  = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
                xstatus     = LPSXCTLGSER_GetXTVEventProgramHandler(cat_handle, locator, &prog_handle);
                if(xstatus == XSTATUS_OK && prog_handle != XPROGHANDLE_ILLEGAL)
                {
                    xstatus = LPSXCTLGSER_GetXTVEventCridInfo(cat_handle, prog_handle, &crid_info);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCreateSignupProperties: ",
                        "LPSXCTLGSER_GetXTVEventCridInfo xstatus = %d",xstatus));
                }
                if(xstatus == XSTATUS_OK)
                {
                    /* Checking for Invalid Series Id*/
                    if(crid_info.series_id == ILLEGAL_SERIES_ID)
                    {
                        /* Invalid Series Id, returning ERROR assuming user trying to do Series Booking for Non-Series Link event */
                        xstatus = XSTATUS_ERROR;
                        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCreateSignupProperties: ",
                            "ILLEGAL_SERIES_ID Acquired = %d xstatus = %d",crid_info.series_id, xstatus));
                    }
                    else
                    {
                        signup_prop->group_id           = crid_info.series_id;
                        /*In case of Series Engine need to set expiry date 0 and XTV will take correct Expiry date from Core */
                        signup_prop->collection_exp_date    = 0;

                        xstatus = LPSXCTLGSER_GetXTVEventSchedulerLocator(cat_handle, prog_handle, &(signup_prop->locator));

                        length  = MW_MAX_EVENT_NAME;
                        /* we store the event name as it is in signup collection property & group name parsing will be done at
                             the time of retrival*/
                        xstatus = LPSXCTLGSER_GetXTVEventName(cat_handle, prog_handle, (XUCHAR*)signup_prop->collection_name, &length);

                        /* Get the default disk storing type for this explicitly booked event */
                        LPSXCTLGSER_GetXTVEventDiskStorageType(cat_handle, prog_handle, (XBOOL*)(&signup_prop->pin_protected));

                        /* Get the start and end guard time set for all kind of booking */
                        XSETUP_GetStartRecordGuardTime((XDURATION *)&(signup_prop->start_extension));
                        XSETUP_GetEndRecordGuardTime((XDURATION *)&(signup_prop->end_extension));

                        xstatus = LPSXCTLGSER_GetXTVEventBookingPriority(cat_handle, prog_handle, &(signup_prop->signup_priority));
                        if((xstatus != XSTATUS_OK) || (signup_prop->signup_priority == CLIENT_GetUserExplicitEventBookingPriority()))
                        {
                            signup_prop->signup_priority = (XULONG)CLIENT_GetDefaultRecurringBookingPriority();
                            xstatus = XSTATUS_OK;
                        }
                    }
                }
#endif
            }
            break;

#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
        case XTV_COLLECTION_TYPE_XPUSH:
            signup_prop->signup_prop_type           = (F_XBOOKING_TYPE_PUSH | F_XBOOKING_TYPE_RECURRING);
            signup_prop->disk_quota_type            = XQUOTA_ID_NETWORK;
            signup_prop->deletion_action            = E_XSIGNUP_DELETION_ACTION_ALL;
            signup_prop->booking_deletion_criteria  = F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL_AND_FAILED;
            signup_prop->signup_visibility_flag     = F_XSIGNUP_VISIBILITY_FLAGS_NONE;
            signup_prop->planner_visibility_flag    = E_XPLANNER_VISIBILITY_RECORD_SUCCESS;
            signup_prop->booking_play_flag          = F_XPLANNER_FLAGS_ON_DEMAND_PLANNER;
            signup_prop->booking_strategy           = F_XBOOKING_STRATEGY_RECORD;
            signup_prop->num_content                = CLIENT_GetMaxAllowedNumPushEvents();
            signup_prop->dont_book_critereia        = F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS;
            signup_prop->start_extension            = 0;
            signup_prop->end_extension              = 0;

            /*By Default this pin_protected is disabled it can be overdidden by client configuration */
            if (TRUE == CLIENT_IsPinProtectedForInteractiveXpush())
            {
                signup_prop->pin_protected          = IsInteractiveXpushService(&(signup_prop->locator));
            }
            else
            {
                signup_prop->pin_protected          = FALSE;
            }
            signup_prop->signup_priority            = MIN_RECURRING_PRIORITY;
            xstatus                         = XSTATUS_OK;
            break;
#endif

        case XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE:
            signup_prop->signup_prop_type           = F_XBOOKING_TYPE_RECURRING;
            signup_prop->disk_quota_type            = XQUOTA_ID_USER;
            signup_prop->deletion_action            = E_XSIGNUP_DELETION_ACTION_BOOKED;
            signup_prop->booking_deletion_criteria  = F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED;
            signup_prop->signup_visibility_flag     = F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER;
            signup_prop->planner_visibility_flag    = E_XPLANNER_VISIBILITY_NONE;
            signup_prop->booking_play_flag          = F_XPLANNER_FLAGS_PLANNER;
            signup_prop->booking_strategy           = F_XBOOKING_STRATEGY_RECORD;
            signup_prop->dont_book_critereia        = F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS;
            signup_prop->signup_priority            = MIN_RECURRING_PRIORITY;
            signup_prop->start_extension            = 0;
            signup_prop->end_extension              = 0;
            xstatus                         = XSTATUS_OK;
            break;

        default :
            break;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupCreateSignupProperties", "Exit"));
    return xstatus;
}

#ifdef FEATURE_PPVR_SUPPORT
XSTATUS LPS_API_XSignupCreateSignupIdListCache(_in_     XTV_COLLECTION_FILTER *collection_filter,
                                               _in_     XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                               _in_out_ XTV_SIGNUP_LIST_CACHE *signup_list_cache,
                                               _out_    ULONG *num_of_signup)
{
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT content_result   = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  *ppvr_result_prop   = NULL;
    DBP_CONTENT_RES_PROP_VALUE  *temp_result_prop   = NULL;
    SIGNUP_NON_LONG_NUMBER_PROPS *num_props_results = NULL;
    SYSTEM_STATUS sstatus = DP_API_STATUS_NO_MEMORY;
    EMD_SIGNUP_PROP signup_prop_id [ ] =
                                        {   EMD_SIGNUP_PROP_AUTO_ID, /* To fill in sign up id list */
                                            EMD_SIGNUP_PROP_AUTO_ID, /* To fill in collection info */
                                            EMD_SIGNUP_PROP_NUM_CONTENT,
                                            EMD_SIGNUP_PROP_EXPIRE_TIME,
                                            EMD_SIGNUP_PROP_START_EXT,
                                            EMD_SIGNUP_PROP_END_EXT,
                                            EMD_SIGNUP_PROP_BOOKING_SAVE,
                                            EMD_SIGNUP_PROP_TYPE
                                        };
    USHORT signup_index = 0;
    USHORT prop_offset = 0;
    USHORT size_of_props = sizeof(signup_prop_id)/sizeof(EMD_SIGNUP_PROP);
    UBYTE filter_stmt[LPS_XFILTER_LIST_SQL_STR_LEN] = {0};
#ifdef FEATURE_XPUSH
    XTV_COLLECTION_INFO collection_info = {0};
    USHORT counter = 0;
    BOOLEAN sign_up_added_to_list = FALSE;
#endif
    ULONG l_collection_type = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupCreateSignupIdListCache ", "Entry"));
    LPS_MUTEX_LOCK;

    LPS_DP_FILTER_GetSignUpDBSQLQuery(collection_filter, xtv_collection_event_filter, num_of_signup, &filter_stmt[0]);
    /* Initialize the filter properties */
    content_request.filter_str = &filter_stmt[0];

    do
    {
        ppvr_result_prop = (DBP_CONTENT_RES_PROP_VALUE *)APIMalloc((*num_of_signup) * \
                                ((sizeof(DBP_CONTENT_RES_PROP_VALUE) * size_of_props)));

        if (NULL == ppvr_result_prop)
        {
            break;
        }

        /* Number properties but the actual datatypes are 'CHAR'/'USHORT' requires seperate memory
         * to query the results from SQL DB
         */
        num_props_results = (SIGNUP_NON_LONG_NUMBER_PROPS *)APIMalloc((*num_of_signup) * \
                                (sizeof(SIGNUP_NON_LONG_NUMBER_PROPS)));

        if (NULL == num_props_results)
        {
            break;
        }

        memset(ppvr_result_prop, 0, ((*num_of_signup) * ((sizeof(DBP_CONTENT_RES_PROP_VALUE) * size_of_props))));
        memset(num_props_results, 0, ((*num_of_signup) * (sizeof(SIGNUP_NON_LONG_NUMBER_PROPS))));

        /* Initialize the result properties */
        for (signup_index = 0; (signup_index < (*num_of_signup)); signup_index++)
        {
            prop_offset = 0;

            temp_result_prop = (&(ppvr_result_prop[(signup_index * size_of_props)]));
            /* Assign properties memory */
            DBP_UPDATE_INT_CONTENT_RES_PROP(temp_result_prop,
                &(signup_list_cache->signup_ids[signup_index]), prop_offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(temp_result_prop,
                &(signup_list_cache->collection_info[signup_index].signup_id), prop_offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(temp_result_prop,
                &(signup_list_cache->collection_info[signup_index].max_recorded_series_events), prop_offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(temp_result_prop,
                &(signup_list_cache->collection_info[signup_index].expiration_date), prop_offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(temp_result_prop,
                &(signup_list_cache->collection_info[signup_index].start_extension), prop_offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(temp_result_prop,
                &(signup_list_cache->collection_info[signup_index].end_extension), prop_offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(temp_result_prop,
                &(num_props_results[signup_index].disk_storing_type), prop_offset);

            DBP_UPDATE_INT_CONTENT_RES_PROP(temp_result_prop,
                &(signup_list_cache->collection_info[signup_index].collection_type), prop_offset);
        }

        /* Initialize the request properties */
        content_request.num_of_req_results = *num_of_signup;
        content_request.content_req_prop.num_props = size_of_props;
        content_request.content_req_prop.prop_id_list = (ULONG *)&signup_prop_id[0];
        content_request.db_type = PVRDB_DB_TYPE_SIGNUP;

        content_result.content_res_props = &ppvr_result_prop[0];
        sstatus = DBP_GetContent(&content_request, &content_result);
        *num_of_signup = content_result.num_of_results_filled;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupCreateSignupIdListCache ",
            "sstatus=0x%x *num_of_signup %ld", sstatus, *num_of_signup));

        if (DP_API_STATUS_OK != sstatus)
        {
            break;
        }

        /* Assigning collection type which has come with filter */
        signup_list_cache->collection_type = collection_filter->collection_type;

        for (signup_index = 0; (signup_index < (*num_of_signup)); signup_index++)
        {
            /* Assigning non LONG property values to application structure */
            signup_list_cache->collection_info[signup_index].disk_storing_type =
                                        (XUCHAR)num_props_results[signup_index].disk_storing_type;

            /* converting 'E_XSIGNUP_PROP_TYPE' to 'XTV_COLLECTION_TYPE' */
            signup_list_cache->collection_info[signup_index].collection_type =
                LPSSIGNUP_ExtractCollectionType(&l_collection_type);
            signup_list_cache->collection_info[signup_index].collection_type = (XTV_COLLECTION_TYPE)l_collection_type;
        }

/* XPush : If(event_is_valid) {add_to_list} else {remove_from_list} */
#ifdef FEATURE_XPUSH
        if (XTV_COLLECTION_TYPE_XPUSH != collection_filter->collection_type)
        {
            break;
        }

        for (signup_index = 0; (signup_index < (*num_of_signup)); signup_index++)
        {
            collection_info.signup_id = signup_list_cache->collection_info[signup_index].signup_id;
            collection_info.collection_type = (XTV_COLLECTION_TYPE)collection_filter->collection_type;
            sign_up_added_to_list = FALSE;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupCreateSignupIdListCache ",
                "sstatus=0x%x filter_mask %x xtv_collect_filter_mask %x",
                sstatus, collection_filter->filter_mask, xtv_collection_event_filter->filter_mask));

            if (XSTATUS_OK == LPSXPUSH_GetGenreMatchedSignupInfo(&collection_info,
                                                    xtv_collection_event_filter,
                                                    &sign_up_added_to_list))
            {
                if ((collection_filter->filter_mask &
                    COLLECTION_LIST_FILTER_RECORDED_EPISODE_MASK) ==
                    COLLECTION_LIST_FILTER_RECORDED_EPISODE_MASK)
                {
                    if ((collection_info.number_of_push_recordings <
                        collection_filter->minimum_num_of_recorded_episodes) &&
                        (sign_up_added_to_list == TRUE))
                    {
                        sign_up_added_to_list = FALSE;
                    }
                }
            }

            if ((sign_up_added_to_list == TRUE))
            {
                signup_list_cache->signup_ids[counter] = signup_list_cache->signup_ids[signup_index];
                signup_list_cache->collection_info[signup_index].max_parental_rating =
                                            (XUSHORT)collection_info.max_parental_rating;
                signup_list_cache->collection_info[signup_index].number_of_push_recordings =
                                            (XUSHORT)collection_info.number_of_push_recordings;
                memcpy(&signup_list_cache->collection_info[counter],
                        &signup_list_cache->collection_info[signup_index],
                        sizeof(XTV_COLLECTION_INFO));
                counter++;
            }
        }

        /* If successfully got at least one sign-up id */
        if (counter > 0)
        {
            sstatus = DP_API_STATUS_OK;
            *num_of_signup = counter;
        }
        else
        {
            sstatus = DP_API_STATUS_NOT_OK;
            *num_of_signup = 0;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupCreateSignupIdListCache ",
            "*num_of_signup=0x%x counter[%x]", *num_of_signup, counter));
#endif
    }while (FALSE);

    if (NULL != ppvr_result_prop)
    {
        APIFree(ppvr_result_prop);
    }

    if (NULL != num_props_results)
    {
        APIFree(num_props_results);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupCreateSignupIdListCache ", "Exit"));

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

XSTATUS LPS_API_XSignupGetNumOfSignups(_in_ XTV_COLLECTION_TYPE coll_type,
                                       _out_ XULONG *total_sgup_booked)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupGetNumOfSignups ", "Entry"));
    LPS_MUTEX_LOCK;

    if((f_signup_db_ready_state == XSIGNUP_READY) && (total_sgup_booked != NULL))
    {
        xstatus = LPSSIGNUP_GetNumItems (coll_type, total_sgup_booked);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupGetNumOfSignups ",
            "xstatus=%d", xstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupGetNumOfSignups ", "Exit"));

    return xstatus;
}
#else
XSTATUS LPS_API_XSignupCreateSignupIdListCache(_in_     XTV_COLLECTION_FILTER *collection_filter,
                                               _in_     XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                               _in_out_ XTV_SIGNUP_LIST_CACHE *signup_list_cache,
                                               _out_    ULONG *num_of_signup)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT counter = 0;
    XSIGNUP_ID *signup_id_list_ptr = NULL;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_HANDLE new_signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = 0;
    ULONG signup_prop_type = 0;
    XSIGNUP_SORT_FUNC_TYPE xsort_type = XSIGNUP_SORT_NAME;
    XTV_COLLECTION_TYPE element_collection_type = XTV_COLLECTION_TYPE_NONE;
    XTV_COLLECTION_INFO collection_info = {0};
    BOOLEAN sign_up_added_to_list = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupCreateSignupIdListCache ", "Entry"));
    LPS_MUTEX_LOCK;

    if ((collection_filter != NULL) && (num_of_signup != NULL) &&
            (f_signup_db_ready_state == XSIGNUP_READY))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCreateSignupIdListCache: ",
            "f_signup_db_ready_state =%d collection_type =%d sort type = %ld num_of_recorded_episodes [%d]",
            f_signup_db_ready_state, collection_filter->collection_type, collection_filter->sort_type,
            collection_filter->minimum_num_of_recorded_episodes));

        if ((NULL != signup_list_cache) &&
            (NULL != signup_list_cache->collection_info) &&
            (NULL != signup_list_cache->signup_ids))
        {
            element_collection_type = collection_filter->collection_type;

            LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
            xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_filter->collection_type);
            GetXsignupSortTypeFromAppSignupSortType(collection_filter->sort_type, &xsort_type);
            xstatus = FilterSignupListHandleBySortType(xsignup_list_handle, xsort_type, collection_filter->collection_type);

            if ((xstatus == XSTATUS_OK) && (xsignup_list_handle != 0))
            {
                signup_id_list_ptr = signup_list_cache->signup_ids;
                /* Search through the items in the sign-up list and find the first sign-up handle */
                xstatus = LPSSIGNUP_FindFirst (xsignup_list_handle, &signup_handle);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCreateSignupIdListCache: ",
                    "LPSSIGNUP_FindFirst xstatus =%d  num_of_signup =%d ", xstatus, *num_of_signup));

                /* Loop through until there is no item in the sighup list */
                while (xstatus == XSTATUS_OK)
                {
                    xstatus = XSTATUS_ERROR;

                    /*If collection type is not of type XTV_COLLECTION_TYPE_XPUSH match the signup's for given collection type
                       since List of XPUSH is seperate and list has only signu's specifice to XPUSH match is avoided for XPUSH , since it is
                       not required */
                    if(collection_filter->collection_type !=XTV_COLLECTION_TYPE_XPUSH)
                    {
                        xstatus = LPSSIGNUP_GetPropNumber (xsignup_list_handle, signup_handle, E_XSIGNUP_PROP_TYPE, &signup_prop_type);
                        element_collection_type = LPSSIGNUP_ExtractCollectionType(&signup_prop_type);
                        if ( collection_filter->collection_type == XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE)
                        {
                                  /* Request is to Get all Signups of Type series and Manual together
                                     Signups are of Type Series , Manual , CSER
                                     Hence for this case if signup is of type series or manual , override the collection type to
                                     XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE
                                     so that signup's gets cached/added  */
                               if( ( element_collection_type == XTV_COLLECTION_TYPE_SERIES ) ||  ( element_collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE ))
                               {
                                     element_collection_type = collection_filter->collection_type;
                               }
                        }
                    }

                    if (element_collection_type == collection_filter->collection_type)
                    {
                        /* Get the sign-up id */
                        xstatus = LPSSIGNUP_GetPropNumber(xsignup_list_handle, signup_handle, E_XSIGNUP_PROP_ID, signup_id_list_ptr);
                        if (xstatus == XSTATUS_OK)
                        {
                            collection_info.signup_id = *signup_id_list_ptr;
                            collection_info.collection_type = (XTV_COLLECTION_TYPE)collection_filter->collection_type;
                            if (collection_filter->collection_type != XTV_COLLECTION_TYPE_XPUSH)
                            {
                                sign_up_added_to_list = TRUE;
                            }
#ifdef FEATURE_XPUSH
                            else
                            {
                                sign_up_added_to_list = FALSE;
                                xstatus |= LPSXPUSH_GetGenreMatchedSignupInfo(&collection_info,
                                                                        xtv_collection_event_filter,
                                                                        &sign_up_added_to_list);
                                if (xstatus == XSTATUS_OK)
                                {
                                    if ((collection_filter->filter_mask &
                                        COLLECTION_LIST_FILTER_RECORDED_EPISODE_MASK) ==
                                        COLLECTION_LIST_FILTER_RECORDED_EPISODE_MASK)
                                    {
                                        if ((collection_info.number_of_push_recordings <
                                            collection_filter->minimum_num_of_recorded_episodes) &&
                                            (sign_up_added_to_list == TRUE))
                                        {
                                            sign_up_added_to_list = FALSE;
                                        }
                                    }
                                }
                            }
#endif
                            if (sign_up_added_to_list == TRUE)
                            {
                                xstatus = LPS_API_XSignupGetCollectionInfo(&collection_info);
                                signup_list_cache->collection_info[counter].signup_id = *signup_id_list_ptr;
                                signup_list_cache->collection_info[counter].max_recorded_series_events =
                                    collection_info.max_recorded_series_events;
                                signup_list_cache->collection_info[counter].expiration_date =
                                    collection_info.expiration_date;
                                signup_list_cache->collection_info[counter].start_extension =
                                    collection_info.start_extension;
                                signup_list_cache->collection_info[counter].end_extension =
                                    collection_info.end_extension;
                                signup_list_cache->collection_info[counter].disk_storing_type =
                                    collection_info.disk_storing_type;
                                signup_list_cache->collection_info[counter].collection_type =
                                    collection_info.collection_type;
                                signup_list_cache->collection_info[counter].number_of_push_recordings =
                                    collection_info.number_of_push_recordings;
                                signup_list_cache->collection_info[counter].max_parental_rating =
                                    collection_info.max_parental_rating;
                                signup_id_list_ptr++;
                                counter++;
                            }
                        }
                        else
                        {
                            *(signup_id_list_ptr) = ILLEGAL_XSIGNUP_ID;
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCreateSignupIdListCache: ",
                                "LPSSIGNUP_GetPropNumber xstatus =%d  ", xstatus));
                        }
                    }
                    else
                    {
                        (*num_of_signup)--;
                    }

                    if ((xstatus == XSTATUS_OK) && (counter < *num_of_signup))
                    {
                        /* Search through the items in the sign-up list and find the next sign-up handle */
                        xstatus = LPSSIGNUP_FindNext (xsignup_list_handle, signup_handle,
                            &new_signup_handle);
                        signup_handle = new_signup_handle;
                    }
                    else
                    {
                        break;
                    }
                }

                /* If successfully got at least one sign-up id */
                if (counter > 0)
                {
                    xstatus = XSTATUS_OK;
                    *num_of_signup = counter;
                }
                else
                {
                    xstatus = XSTATUS_ERROR;
                    *num_of_signup= 0;
                }
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCreateSignupIdListCache: ",
                    "num_of_signups = %d",*num_of_signup));
            }
            }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCreateSignupIdListCache: ",
                "xsignup_list_handle = NULL"));
        }
    }
    if (xstatus == XSTATUS_OK)
    {
        signup_list_cache->collection_type = collection_filter->collection_type;
    }
    else if (f_signup_db_ready_state!=XSIGNUP_READY && num_of_signup!=NULL)
    {
        *num_of_signup=0;
        xstatus = XSTATUS_OK;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupCreateSignupIdListCache: ",
        " xstatus=%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupCreateSignupIdListCache ", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XSignupGetNumOfSignups(_in_ XTV_COLLECTION_TYPE coll_type,
                                       _out_ XULONG *total_sgup_booked)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupGetNumOfSignups ", "Entry"));
    LPS_MUTEX_LOCK;

    if((f_signup_db_ready_state == XSIGNUP_READY) && (total_sgup_booked != NULL))
    {
        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
        signup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(coll_type);
        xstatus = LPSSIGNUP_GetNumItems (signup_list_handle, total_sgup_booked);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupGetNumOfSignups ",
        "xstatus=%d", xstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupGetNumOfSignups ", "Exit"));

    return xstatus;
}
#endif

XSTATUS LPS_API_XSignupSetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type,
            _in_ XTV_COLLECTION_PROP_MASK prop_mask, _in_ ULONG val)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;
    XSIGNUP_HANDLE      signup_handle   = XSIGNUP_ILLEGAL_HANDLE;
    XCATHANDLE          cat_handle      = XCATHANDLE_ILLEGAL;
    E_EXT_XSIGNUP_PROP  prop_num        = 0;
    XSIGNUP_LIST_HANDLE     xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;

    if ( (signup_id == ILLEGAL_XSIGNUP_ID) || (f_signup_db_ready_state != XSIGNUP_READY) )
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_XSignupSetPropNumber ",
            "[ Pre conditions fail ]"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupSetPropNumber ", "Entry"));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetPropNumber: ", "prop_mask =%d",prop_mask));
    LPS_MUTEX_LOCK;

    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);
    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
    {
        cat_handle  = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSSIGNUP_FindById (xsignup_list_handle, signup_id, &signup_handle);
        if(xstatus == XSTATUS_OK)
        {
            switch(prop_mask)
            {
             case XTV_PROP_START_EXTENSION_MASK:
                 prop_num = E_XSIGNUP_PROP_START_EXT;
                 break;
             case XTV_PROP_END_EXTENSION_MASK:
                 prop_num = E_XSIGNUP_PROP_END_EXT;
                 break;
             case XTV_PROP_MAX_RECORDED_SERIES_EVENTS_MASK:
                 prop_num = E_XSIGNUP_PROP_NUM_CONTENT;
                 break;
             case XTV_PROP_PIN_PROTECTED_MASK:
                 prop_num = E_XSIGNUP_PROP_BOOKING_SAVE;
                 LPSEVENT_ResetUpdatedNotifiedToEPGFlag();
                 if(val)
                 {
                     val = E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE;
                 }
                 else
                 {
                     val = E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL;
                 }
                 break;
            case XTV_PROP_BOOKING_TIME_MASK:
                prop_num = E_XSIGNUP_PROP_BOOKING_TIME;
                break;
            case XTV_PROP_EXPIRATION_DATE_MASK:
                prop_num = E_XSIGNUP_PROP_EXPIRE_TIME;
                break;
             case XTV_PROP_EPISODE_START_TIME:
                prop_num = E_XSIGNUP_PROP_EPISODE_START_TIME;
                break;
             default:
                xstatus = XSTATUS_ERROR;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetPropNumber: ",
                    "default case xstatus =%d",xstatus));
                break;
            }
            if(xstatus == XSTATUS_OK)
            {
                xstatus = LPSSIGNUP_SetPropNumber(xsignup_list_handle, signup_handle, prop_num, val);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetPropNumber: ",
                    "LPSSIGNUP_SetPropNumber xstatus=%d", xstatus));
                xstatus |= LPSSIGNUP_PropagateProperty(xsignup_list_handle, cat_handle, signup_handle, prop_num);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetPropNumber: ",
                    "LPSSIGNUP_PropagateProperty xstatus=%d", xstatus));
            }
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetPropNumber: ",
                "LPSSIGNUP_FindById xstatus=%d", xstatus));
        }
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetPropNumber: ",
        "xstatus=%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupSetPropNumber ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_GetGroupLockStatus(_in_ LOCATOR *group_locator, _in_ XULONG pref_type,
    _out_ BOOLEAN *is_locked)
{
    XSTATUS    xstatus   = XSTATUS_ERROR;
    XSIGNUP_ID signup_id = XSIGNUP_ILLEGAL_ID;
    XBOOL      value     = XFALSE;
    XCHAR pref_id_buffer[BUFFER_STR_SIZE] = {0,};

    if ((group_locator == NULL) ||
        (is_locked == NULL) ||
        (group_locator->loc_type != LOCATOR_TYPE_GROUP_CONTENT))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetGroupLockStatus ",
            "[ ILLEGAL Input Parameters ]"));
        return xstatus;
    }

    if (f_signup_db_ready_state != XSIGNUP_READY)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetGroupLockStatus ",
            "[ Pre conditions fail ]"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_GetGroupLockStatus ", "Entry"));

    LPS_MUTEX_LOCK;

    if (pref_type == XTV_EVENT_PREF_SIGNUP)
    {
        xstatus = LPS_API_UTIL_GetSignupIdFromCU(group_locator->content_identifier, &signup_id, sizeof(signup_id));
        if ( (xstatus == XSTATUS_OK) && (signup_id != XSIGNUP_ILLEGAL_ID) )
        {
            ULONG l_value = 0;
            xstatus = LPS_API_XSignupGetPropNumber(signup_id, XTV_COLLECTION_TYPE_SERIES,
                XTV_PROP_PIN_PROTECTED_MASK, &l_value);
            value = (XBOOL)l_value;
        }
    }
    else if (pref_type == XTV_EVENT_PREF_SERIES)
    {
        xstatus = UpdatePrefIdBuffer(group_locator, XSIGNUP_LIST_ILLEGAL, pref_type, pref_id_buffer);

        if (xstatus == XSTATUS_OK)
        {
            xstatus = XSIGNUP_GetGroupLockStatus(pref_id_buffer, TRUE, &value);
        }
    }
#ifdef FEATURE_PPVR_SUPPORT
    else if(pref_type == XTV_EVENT_PREF_PDL_GROUP)
    {
        xstatus = LPSDP_IsPdlGroupLocked(group_locator,&value);
    }
#endif /* FEATURE_PPVR_SUPPORT */

    if (xstatus == XSTATUS_OK)
    {
        *is_locked = value;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetGroupLockStatus: ",
        "is_locked = %d, xstatus = %d", *is_locked, xstatus));

    LPS_MUTEX_UNLOCK;

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_GetGroupLockStatus ", "Exit"));

    return xstatus;
}


XSTATUS LPS_API_XSignupSetDiskStoreType(_in_ LOCATOR *locator, _in_ XULONG pref_type,
    _in_ DISK_STORE_OPTION *disk_store_option)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;
    XSIGNUP_LIST_HANDLE     xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;
    ULONG val = disk_store_option->disk_store_type;
    XCHAR prop_name_buffer[BUFFER_STR_SIZE];
    XCHAR pref_id_buffer[BUFFER_STR_SIZE];

    if (f_signup_db_ready_state != XSIGNUP_READY)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_XSignupSetDiskStoreType ",
            "[ Pre conditions fail ]"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupSetDiskStoreType ", "Entry"));

    LPS_MUTEX_LOCK;

    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();

    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);

    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
    {
        xstatus = UpdatePrefIdBuffer(locator, xsignup_list_handle, pref_type, pref_id_buffer);
        LPSEVENT_ResetUpdatedNotifiedToEPGFlag();
        sprintf((char *)prop_name_buffer,"property:///[E_XSIGNUP_PROP_BOOKING_SAVE]///[%d]", (int)val);

        if (xstatus == XSTATUS_OK)
        {
            xstatus |= LPSSIGNUP_PropagatePropertyEx(xsignup_list_handle,
                                                        pref_id_buffer, prop_name_buffer,
                                                        disk_store_option->is_explicit_book_req,
                                                        disk_store_option->disk_event_type);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetDiskStoreType: ",
                "LPSSIGNUP_PropagatePropertyEx xstatus = %d", xstatus));
        }

        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetPropNumber: ",
        "xstatus = %d", xstatus));

    LPS_MUTEX_UNLOCK;

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupSetPropNumber ", "Exit"));
    return xstatus;
}
XSTATUS LPS_API_XSignupGetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type,
    _in_ XTV_COLLECTION_PROP_MASK prop_mask, _out_ ULONG *val)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;
    XSIGNUP_HANDLE      signup_handle   = XSIGNUP_ILLEGAL_HANDLE;
    E_EXT_XSIGNUP_PROP  prop_num        = 0;
    XSIGNUP_LIST_HANDLE     xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;

    if ( (val == NULL) || (signup_id == ILLEGAL_XSIGNUP_ID) || (f_signup_db_ready_state != XSIGNUP_READY) )
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_XSignupGetPropNumber ",
            "[ Pre conditions fail ]"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupGetPropNumber ", "Entry"));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetPropNumber: ",
        "signup_id=%d val =%d f_signup_db_ready_state =%d",signup_id,val,f_signup_db_ready_state));
    LPS_MUTEX_LOCK;

    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);
    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
    {
        xstatus = LPSSIGNUP_FindById (xsignup_list_handle, signup_id, &signup_handle);
        if(xstatus == XSTATUS_OK)
        {
            switch(prop_mask)
            {
             case XTV_PROP_START_EXTENSION_MASK:
                 prop_num = E_XSIGNUP_PROP_START_EXT;
                 break;
             case XTV_PROP_END_EXTENSION_MASK:
                 prop_num = E_XSIGNUP_PROP_END_EXT;
                 break;
             case XTV_PROP_EXPIRATION_DATE_MASK:
                 prop_num = E_XSIGNUP_PROP_EXPIRE_TIME;
                 break;
             case XTV_PROP_BOOKING_TIME_MASK:
                 prop_num = E_XSIGNUP_PROP_BOOKING_TIME;
                 break;
             case XTV_PROP_MAX_RECORDED_SERIES_EVENTS_MASK:
                 prop_num = E_XSIGNUP_PROP_NUM_CONTENT;
                 break;
             case XTV_PROP_PIN_PROTECTED_MASK:
                 prop_num = E_XSIGNUP_PROP_BOOKING_SAVE;
                 break;

            case XTV_PROP_COLLECTION_MASK:
                 prop_num = E_XSIGNUP_PROP_TYPE;
                 break;
             default:
                xstatus = XSTATUS_ERROR;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetPropNumber: ",
                    "default case xstatus =%d", xstatus));
                break;
            }
            if(xstatus == XSTATUS_OK)
            {
                xstatus|=LPSSIGNUP_GetPropNumber(xsignup_list_handle, signup_handle, prop_num, val);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetPropNumber: ",
                    "LPSSIGNUP_FindById xstatus=%d ", xstatus));
            }
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetPropNumber: ",
                "LPSSIGNUP_FindById xstatus=%d ", xstatus));
        }
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetPropNumber: ",
        "xstatus=%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupGetPropNumber ", "Exit"));

    return xstatus;
}

XSTATUS
    LPS_API_XSignupGetBooleanProperty(_in_ XSIGNUP_ID signup_id,
                                      _in_ XTV_COLLECTION_TYPE collection_type,
                                      _in_ XTV_COLLECTION_PROP_MASK prop_mask,
                                      _out_ XBOOL *val)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_HANDLE  signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    E_EXT_XSIGNUP_PROP signup_prop_id  = 0;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;

    if ((val == NULL) || (signup_id == ILLEGAL_XSIGNUP_ID) ||
        (f_signup_db_ready_state != XSIGNUP_READY) )
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_XSignupGetBooleanProperty ",
            "[ Pre conditions fail ]"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," LPS_API_XSignupGetBooleanProperty ", "Entry"));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XSignupGetBooleanProperty: ","signup_id=%d val =%d f_signup_db_ready_state =%d",
        signup_id,val,f_signup_db_ready_state));

    LPS_MUTEX_LOCK;

    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);
    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
    {
        xstatus = LPSSIGNUP_FindById (xsignup_list_handle, signup_id, &signup_handle);
        if(xstatus == XSTATUS_OK)
        {
            switch(prop_mask)
            {
#ifdef FEATURE_SYNC_AND_GO
                case XTV_PROP_IS_TRANSCODE:
                    signup_prop_id = E_XSIGNUP_PROP_IS_TRANSCODE;
                    break;
#endif /* FEATURE_SYNC_AND_GO */
             default:
                xstatus = XSTATUS_ERROR;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetBooleanProperty: ",
                    "default case xstatus =%d", xstatus));
                break;
            }
            if(xstatus == XSTATUS_OK)
            {
                xstatus = LPSSIGNUP_GetPropBool(xsignup_list_handle, signup_handle, signup_prop_id, val);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetBooleanProperty: ",
                    "LPSSIGNUP_FindById xstatus=%d ", xstatus));
            }
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetBooleanProperty: ",
                "LPSSIGNUP_FindById xstatus=%d ", xstatus));
        }
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetBooleanProperty: ",
        "xstatus=%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupGetBooleanProperty ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XSignupGetSignupIdFromXtvLocator(_in_ LOCATOR *xtv_event_locator,
    _out_ XSIGNUP_ID *signup_id)
{
    XSTATUS                 xstatus         = XSTATUS_ERROR ;
    XSIGNUP_HANDLE          signup_handle   = {0}           ;
    XTV_COLLECTION_TYPE     collection_type = XTV_COLLECTION_TYPE_SERIES;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupGetSignupIdFromXtvLocator ", "Entry"));
    LPS_MUTEX_LOCK;

    if((xtv_event_locator != NULL) &&
        (xtv_event_locator->loc_type == LOCATOR_TYPE_XTV_EVENT) &&
        (signup_id != NULL))
    {
        xstatus = LPS_API_XSignupGetSignupHandleFromXtvLocator(xtv_event_locator, &collection_type, &signup_handle);

        if(xstatus == XSTATUS_OK)
        {
            if(signup_handle.id != ILLEGAL_SERIES_ID)
            {
                *signup_id = signup_handle.id;
            }
            else
            {
                xstatus =XSTATUS_ERROR;
            }
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupGetSignupIdFromXtvLocator ", "Exit"));

    return xstatus;
}

/* This function will do the sign up */
XSTATUS LPS_API_XSignupProcessSignupAction(_in_ XTV_SIGNUP_PROP *signup_prop,
    _in_ XSIGNUP_HANDLE signup_handle)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;
    ULONG               temp_storage        = 0;
    XBOOL               is_guard_time_on    = XFALSE;

    if ( (signup_prop == NULL) || (signup_handle.id == ILLEGAL_XSIGNUP_ID) || (f_signup_db_ready_state != XSIGNUP_READY) )
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_XSignupProcessSignupAction ",
            "[ Pre conditions fail ]"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupProcessSignupAction ", "Entry"));
    LPS_MUTEX_LOCK;

    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
    signup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(signup_prop->collection_type);
    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(signup_list_handle))
    {
        LPSSIGNUP_StartProcess(signup_list_handle,signup_handle);
        /* Set the booking type property */
        xstatus = LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_TYPE,signup_prop->signup_prop_type);

        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_EXPIRE_TIME, signup_prop->collection_exp_date);

        xstatus |= LPSSIGNUP_SetPropString(signup_list_handle, signup_handle, E_XSIGNUP_PROP_SHORT_NAME, (signup_prop->collection_name));

        xstatus |= LPSSIGNUP_SetPropString(signup_list_handle, signup_handle, E_XSIGNUP_PROP_MEDIA_URL, signup_prop->media_url);

        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_DELETION_ACTION, (signup_prop->deletion_action));

        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,(signup_prop->booking_deletion_criteria));

        xstatus |= LPSSIGNUP_SetPropNumber (signup_list_handle, signup_handle, E_XSIGNUP_PROP_START_EXT, (signup_prop->start_extension));

        xstatus |= LPSSIGNUP_SetPropNumber (signup_list_handle, signup_handle, E_XSIGNUP_PROP_END_EXT, (signup_prop->end_extension));

        if((signup_prop->start_extension > 0) || (signup_prop->end_extension > 0))
        {
            is_guard_time_on = XTRUE;
        }
        xstatus |= LPSSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_IS_GUARD_TIME_ON, is_guard_time_on);

        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_DONT_BOOK_CRITERIA, signup_prop->dont_book_critereia);

        if(signup_prop->num_content !=0)
        {
            xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_NUM_CONTENT, (signup_prop->num_content) );
        }
        /* set the booking priority */
        temp_storage = signup_prop->signup_priority + (signup_handle.id % RECURRING_PRIORITY_RANGE);
        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_PRIORITY, temp_storage);

        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_STRATEGY, (signup_prop->booking_strategy) );

        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS, (signup_prop->signup_visibility_flag) );

        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_PLANNER_VISIBILITY, (signup_prop->planner_visibility_flag) );

        /* Series booking data should stored in the User quota and not int the network quota */
        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_DISK_QUOTA,(signup_prop->disk_quota_type));

        /* set the pin protection flag */
        if ( signup_prop->pin_protected == TRUE )
        {
            xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE);
        }
        else
        {
            xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL);
        }

        xstatus |= LPSSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_RESOLVE, (XBOOL) XTRUE);

        xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS, (signup_prop->booking_play_flag));
    #ifdef FEATURE_XPUSH
        if(signup_prop->collection_type ==XTV_COLLECTION_TYPE_XPUSH)
        {
            xstatus |= LPSSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_IS_RECORD_LED_ON,XFALSE);
    #ifdef FEATURE_BDL
            xstatus |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_PARTIAL_CHUNK_POLICY, F_XPARTIAL_CHUNK_POLICY_FULL);
    #endif
        }
    #endif
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		 if(signup_prop->collection_type ==XTV_COLLECTION_TYPE_CSER)
		 {
			  xstatus |= LPSSIGNUP_SetPropBool(signup_list_handle, signup_handle, E_XSIGNUP_PROP_IS_RECORD_LED_ON,XFALSE);
		 }
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

        if (signup_prop->collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE && signup_prop->manual_record_frequency == MANUAL_RECORD_FREQUENCY_SELECT_DAYS)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupProcessSignupAction :",
                "LPSSIGNUP_SetPropNumber E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS with [%d] "
                "E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS signup_prop->manual_record_frequency [%d] "
                "E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS signup_prop->manual_record_select_days [%d] "
                "E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS signup_prop->collection_type [%d] ",
                signup_prop->manual_record_select_days, signup_prop->manual_record_frequency,
                signup_prop->manual_record_select_days, signup_prop->collection_type));

            xstatus |= LPSSIGNUP_SetPropNumber(signup_list_handle, signup_handle,
                E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS, (signup_prop->manual_record_select_days) );
        }

        #ifdef FEATURE_FOLDER_SUPPORT
        /* This tags the event with the folder id */
        xstatus |= XSIGNUP_SetPropNumber(signup_list_handle,signup_handle,E_XSIGNUP_PROP_XTAG_HANDLE,signup_prop->folder_id);
        #endif
        /* Finish the Sign up process which has been initiated */
        xstatus |= LPSSIGNUP_FinishProcess (signup_list_handle, signup_handle, XTRUE);

        LPSSIGNUP_UNLockXSignupDB(signup_list_handle);
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupProcessSignupAction :",
            "LPSSIGNUP_GetFilterSignupListHandle Lock to DB failed "));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupProcessSignupAction: ",
        "return xstatus= %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupProcessSignupAction ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XSignupValidate(_in_ XTV_SIGNUP_PROP *signup_prop,
    _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XSIGNUP_LIST_HANDLE         signup_list_handle  = XSIGNUP_LIST_ILLEGAL;
    XPUSH_CRID          crid            = {{0}};
    XULONG              num_signup_entries  = 0;
    XULONG              max_signup_entries  = 0;
    XULONG  num_active_signups = 0;
    XBOOL add_signup = XFALSE;

    if ((signup_handle == NULL)|| (signup_prop == NULL) || (f_signup_db_ready_state != XSIGNUP_READY))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_SignupValidateSignup ",
            "[ Pre conditions fail ]"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_SignupValidateSignup ", "Entry"));
    LPS_MUTEX_LOCK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SignupValidateSignup: ",
        " signup_prop->collection_type=%d",signup_prop->collection_type));

    switch(signup_prop->collection_type)
    {
        case XTV_COLLECTION_TYPE_SERIES:
            LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
            max_signup_entries = EPGE_MAX_NUM_COLLECTION_SIGNUP ;
            break;

#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
        case XTV_COLLECTION_TYPE_XPUSH:
            max_signup_entries = EPGE_MAX_NUM_PUSH_SIGNUP ;
            break;
#endif

        default:
            break;
    }

    signup_list_handle  = LPSSIGNUP_GetFilterSignupListHandle(signup_prop->collection_type);
    xstatus             = CreateCrid(&crid, signup_prop->group_id,signup_prop->collection_type);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SignupValidateSignup: ",
        "CreateCrid xstatus =%d",xstatus));

    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(signup_list_handle))
    {
        xstatus = LPSSIGNUP_FindByCrid (signup_list_handle, signup_handle, &crid);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SignupValidateSignup :",
                 "LPSSIGNUP_FindByCrid return xstatus =%d", xstatus));
        if (xstatus != XSTATUS_OK)
        {
#ifdef FEATURE_PPVR_SUPPORT
            xstatus = LPSSIGNUP_GetNumItems(signup_prop->collection_type, &num_signup_entries);
#else
            xstatus = LPSSIGNUP_GetNumItems(signup_list_handle, &num_signup_entries);
#endif
            if(xstatus == XSTATUS_OK )
            {
                if(num_signup_entries >= max_signup_entries)
                {
                    FindActiveSignupsFromSignupList(signup_prop->collection_type,
                                                    &num_active_signups);

                    if (num_active_signups >= max_signup_entries)
                    {
                        xstatus = (XSTATUS)XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT;
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SignupValidateSignup: ",
                                 "num_signup_entries > max_signup_entries"));
                    }
                    else
                    {
                        add_signup = XTRUE;
                    }
                }
                else
                {
                    add_signup = XTRUE;
                }

                if (XTRUE == add_signup)
                {
                    xstatus = LPSSIGNUP_Add (signup_list_handle, &crid, signup_handle);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                             "LPS_API_SignupValidateSignup: ",
                             "LPSSIGNUP_Add xstatus =%d", xstatus));
                }
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "LPS_API_SignupValidateSignup: ",
                         "LPSSIGNUP_GetNumItems xstatus =%d", xstatus));
            }
        }
        else
        {
            xstatus = (XSTATUS)XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
        }

        LPSSIGNUP_UNLockXSignupDB(signup_list_handle);
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SignupValidateSignup ",
            "to DB failed "));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SignupValidateSignup ",
        "return xstatus =%d",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_SignupValidateSignup ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XSignupDelete(_in_ XTV_COLLECTION_TYPE collection_type,
    _in_ ULONG group_id, _in_ XTV_EVENT_CANCEL_OPTION cancel_option,
    _out_ XSIGNUP_ID *removed_signup_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;

    if ((GROUP_PROGRAMME_ID_ILLEGAL == group_id) || (f_signup_db_ready_state != XSIGNUP_READY))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_XSignupDelete ",
            "[ Pre conditions fail ]"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupDelete ", "Entry"));
    LPS_MUTEX_LOCK;

    xstatus = LPSSIGNUP_GetSignupHandleFromGroupId(collection_type,group_id,&signup_handle);
    if(xstatus == XSTATUS_OK)
    {
        if (NULL != removed_signup_id)
        {
            *removed_signup_id = signup_handle.id;
        }

        xstatus = LPSSIGNUP_Delete(collection_type, signup_handle, cancel_option);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XSignupDelete ", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XSignupCheckGroupNameSignalingUsed(_in_ XSIGNUP_ID signup_id,
                                                   _in_ XTV_COLLECTION_TYPE collection_tpe,
                                                   _out_ XBOOL *is_used)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;
    UBYTE               name[MAX_SERIES_EVENT_NAME] = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupCheckGroupNameSignalingUsed ", "Entry"));
    LPS_MUTEX_LOCK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCheckGroupNameSignalingUsed: ",
        "signup_id = %d collection_tpe= %d f_signup_db_ready_state = %d", signup_id,collection_tpe, f_signup_db_ready_state));

    if (is_used != NULL)
    {
        if (collection_tpe == XTV_COLLECTION_TYPE_SERIES || collection_tpe == XTV_COLLECTION_TYPE_XPUSH)
        {
            if (signup_id != ILLEGAL_XSIGNUP_ID && (f_signup_db_ready_state == XSIGNUP_READY))
            {
                xstatus = GetGroupNameFromSignup(signup_id, collection_tpe, name);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCheckGroupNameSignalingUsed: ",
                    " GetGroupNameFromSignup xstatus=%d", xstatus));
            }

            if (xstatus == XSTATUS_OK)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCheckGroupNameSignalingUsed: ",
                    "calling CheckGroupNameSignaling"));
                CheckGroupNameSignaling(name, is_used);
            }
        }

        else
        {
             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupCheckGroupNameSignalingUsed: ",
                "Booking_type is not Push or Series"));
            *is_used = XFALSE;
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XSignupCheckGroupNameSignalingUsed ", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XSignupGetGroupName(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_tpe, _out_ XSTRING series_name)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;
    UBYTE               name[MAX_SERIES_EVENT_NAME] = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupGetGroupName ", "Entry"));
    LPS_MUTEX_LOCK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetGroupName: ",
        "signup_id = %d collection_tpe= %d f_signup_db_ready_state =%d", signup_id,
        collection_tpe, f_signup_db_ready_state));

    if (series_name != NULL)
    {
        if (signup_id != ILLEGAL_XSIGNUP_ID && (f_signup_db_ready_state == XSIGNUP_READY))
        {
            xstatus = GetGroupNameFromSignup(signup_id, collection_tpe, name);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetGroupName: ",
                " GetGroupNameFromSignup xstatus=%d",xstatus));
        }

        if (xstatus == XSTATUS_OK)
        {
            /*ULive00693793 need to parse the string and extract group name here, in case of rollforward.*/
            if ( collection_tpe == XTV_COLLECTION_TYPE_SERIES || collection_tpe == XTV_COLLECTION_TYPE_XPUSH )
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetGroupName: ",
                    "Booking_type is Push or Series, calling LPSSIGNUP_ExtractGroupName"));
                LPSSIGNUP_ExtractGroupName(name, XTRUE, series_name);
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetGroupName: ",
                    "Booking_type is not push/Series: copy group name"));
                APIStrCpy(series_name, name);
            }
        }
    }

    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetGroupName: ",
            " series_name is NULL"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupGetGroupName ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XSignupGetGroupNamefromEventName(_in_ XSTRING event_name, _in_ XBOOL copy_default_group_name, _out_ XSTRING series_name)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupGetGroupNamefromEventName ", "Entry"));
    LPS_MUTEX_LOCK;

    xstatus = LPSSIGNUP_ExtractGroupName(event_name, copy_default_group_name, series_name);

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupGetGroupNamefromEventName ", "Exit"));

    return xstatus;

}

XSTATUS LPS_API_XSignupSetGroupName(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_tpe, _in_ XSTRING series_name)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;
    XSIGNUP_HANDLE      signup_handle   = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle =XSIGNUP_LIST_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_API_XSignupSetGroupName ", "Entry"));
    LPS_MUTEX_LOCK;

    if(signup_id != ILLEGAL_XSIGNUP_ID && (f_signup_db_ready_state == XSIGNUP_READY))
    {
        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_tpe);
        xstatus = LPSSIGNUP_FindById(xsignup_list_handle, signup_id, &signup_handle);
    }

    if(xstatus == XSTATUS_OK)
    {
        if(series_name != NULL)
        {
            xstatus =  LPSSIGNUP_SetPropString(xsignup_list_handle, signup_handle,
                            E_XSIGNUP_PROP_SHORT_NAME, series_name);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetGroupName: ",
                " LPSSIGNUP_SetPropString xstatus=%d",xstatus));
        }
        else
        {
            xstatus = XSTATUS_ERROR;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupSetGroupName: ",
                " series_name == NULL"));
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupSetGroupName ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XSignupGetManualRecordFrequency(_in_ XSIGNUP_ID signup_id, _out_ XULONG* manual_record_frequency)
{
    XSTATUS                 xstatus                     = XSTATUS_ERROR;
    XSIGNUP_LIST_HANDLE     xsignup_list_handle         = XSIGNUP_LIST_ILLEGAL;
    XSIGNUP_HANDLE          signup_handle               = XSIGNUP_ILLEGAL_HANDLE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupGetManualRecordFrequency", "Entry"));
    LPS_MUTEX_LOCK;

    if ((signup_id != ILLEGAL_XSIGNUP_ID) && (manual_record_frequency != NULL)
            && (f_signup_db_ready_state == XSIGNUP_READY))
    {
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE);
        xstatus = LPSSIGNUP_FindById(xsignup_list_handle, signup_id, &signup_handle);
        if(XSTATUS_OK == xstatus)
        {
            xstatus = LPSMANREC_GetXTVEventManualRecordFrequencyFromCrid(
                signup_handle,manual_record_frequency);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupGetManualRecordFrequency: ",
        " xstatus = %d",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XSignupGetManualRecordFrequency", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XSignupGetManualRecordServiceLocator(_in_ XSIGNUP_ID signup_id, _out_ LOCATOR* srv_loc)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;
    XSIGNUP_HANDLE      signup_handle       = XSIGNUP_ILLEGAL_HANDLE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupGetManualRecordServiceLocator", "Entry"));
    LPS_MUTEX_LOCK;

    if ((signup_id != ILLEGAL_XSIGNUP_ID) && (srv_loc != NULL)
            && (f_signup_db_ready_state == XSIGNUP_READY))
    {
        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE);

        if (xsignup_list_handle != XSIGNUP_LIST_ILLEGAL)
        {
            xstatus = LPSSIGNUP_FindById(xsignup_list_handle, signup_id, &signup_handle);

            if ( xstatus == XSTATUS_OK)
            {
                xstatus = LPSMANREC_GetXTVEventManualRecordServiceLocatorFromCrid(&signup_handle,srv_loc);
            }
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetManualRecordServiceLocator: ",
                "xsignup_list_handle is not valid!!"));
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetManualRecordServiceLocator ",
        "xstatus = %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XSignupGetManualRecordServiceLocator", "Exit"));
    return xstatus;
}

BOOLEAN LPS_API_XSignupIsEventPartOfCollection(_in_ LOCATOR *event_loc, _in_out_ XTV_COLLECTION_INFO *xtv_collection_info)
{
    XSTATUS         xstatus          = XSTATUS_ERROR;
    CRID_INFO       crid_info        = {0};
    XPUSH_CRID      xpush_crid = {{0}};
    XSIGNUP_HANDLE  signup_handle    = XSIGNUP_ILLEGAL_HANDLE;
    BOOLEAN         is_booked = FALSE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;
    XULONG series_id = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection", "Entry"));
    LPS_MUTEX_LOCK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
        "event_loc = %p  xtv_collection_info = %p",event_loc,xtv_collection_info));

    if((event_loc != NULL) && (xtv_collection_info != NULL) && (f_signup_db_ready_state == XSIGNUP_READY))
    {
        if(event_loc->loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
                "[ loc_type = LOCATOR_TYPE_XTV_EVENT]"));

            /* If this function able to find the sign up handler then it must present in Sign up DB */
            xstatus = LPS_API_XSignupGetSignupHandleFromXtvLocator(event_loc,&(xtv_collection_info->collection_type), &signup_handle);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
                "LPS_API_XSignupGetSignupHandleFromXtvLocator returned: xstatus = [%d]", xstatus ));

            xstatus = LPS_API_UTIL_GetSeriesId(event_loc, &series_id);
        }
        else if (event_loc->loc_type == LOCATOR_TYPE_GROUP_CONTENT)
        {
             xstatus = LPS_API_UTIL_GetSeriesIdFromCU(event_loc->content_identifier,
                                      &series_id,
                                      sizeof(series_id));
             if (XSTATUS_OK == xstatus)
             {
                xstatus = LPSSIGNUP_GetSignupHandleFromGroupId(xtv_collection_info->collection_type, series_id, &signup_handle);
             }

             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
                "LPS_API_XSignupGetSignupHandleFromXtvLocator returned: xstatus = [%d]", xstatus ));
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
                "[ loc_type = LOCATOR_TYPE_DVB_EVENT]"));
            if(LPSDVBEIM_GetCRIDInfoFromEvent(event_loc, &crid_info) == OK)
            {
                sprintf((char*)xpush_crid.buf, "%s%u", CRID_SERIES_START, crid_info.series_id);

                LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
                xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);
                xstatus = LPSSIGNUP_FindByCrid (xsignup_list_handle, &signup_handle, &xpush_crid);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
                    "LPSSIGNUP_FindByCrid returned: xstatus = [%d]", xstatus ));
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
                    "[ DVBEIM_GetCRIDInfoFromEvent status ERROR]"));
            }
        }

        if (xstatus == XSTATUS_OK && signup_handle.id != XSIGNUP_ILLEGAL_ID)
        {
            is_booked = TRUE;

            xtv_collection_info->signup_id = signup_handle.id;
            xtv_collection_info->series_id = series_id;
            LPS_API_XSignupGetCollectionInfo(xtv_collection_info);
#ifdef FEATURE_XPUSH
            /*get xpush related signup information*/
            if(xtv_collection_info->collection_type == XTV_COLLECTION_TYPE_XPUSH)
            {
                xstatus = LPSXPUSH_GetGenreMatchedSignupInfo(xtv_collection_info, NULL, NULL);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
                    "[ LPSXPUSH_GetGenreMatchedSignupInfo xstatus = %d]", xstatus));
            }
#endif
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
                "[ xstatus = %d signup_handle.id =%d]", xstatus,signup_handle.id ));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection: ",
            "invalid param: [ event_loc = %p f_signup_db_ready_state =%d]",event_loc,f_signup_db_ready_state));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection ",
        "Is Event booked = %d",is_booked));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XSignupIsEventPartOfCollection", "Exit"));

    return (is_booked);
}

XSTATUS LPS_API_XSignupGetCollectionInfo(_in_out_  XTV_COLLECTION_INFO *collection_info)
{
    XSTATUS xstatus             = XSTATUS_ERROR ;
    ULONG   disk_storing_type   = 0             ;
    XULONG  collection_type     = 0             ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupGetCollectionInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(collection_info != NULL && (f_signup_db_ready_state == XSIGNUP_READY))
    {

                xstatus = LPS_API_XSignupGetPropNumber((XSIGNUP_ID)collection_info->signup_id, collection_info->collection_type,
                        XTV_PROP_END_EXTENSION_MASK, &(collection_info->end_extension));

                xstatus |= LPS_API_XSignupGetPropNumber((XSIGNUP_ID)collection_info->signup_id, collection_info->collection_type,
                        XTV_PROP_START_EXTENSION_MASK, &(collection_info->start_extension));

                xstatus |= LPS_API_XSignupGetPropNumber((XSIGNUP_ID)collection_info->signup_id,collection_info->collection_type,
                        XTV_PROP_EXPIRATION_DATE_MASK, &(collection_info->expiration_date));

                xstatus |= LPS_API_XSignupGetPropNumber((XSIGNUP_ID)collection_info->signup_id, collection_info->collection_type,
                        XTV_PROP_MAX_RECORDED_SERIES_EVENTS_MASK, &(collection_info->max_recorded_series_events));

                xstatus |= LPS_API_XSignupGetPropNumber((XSIGNUP_ID)collection_info->signup_id, collection_info->collection_type,
                        XTV_PROP_PIN_PROTECTED_MASK, &(disk_storing_type));
                collection_info->disk_storing_type = (XUCHAR)disk_storing_type;

                xstatus |= LPS_API_XSignupGetPropNumber((XSIGNUP_ID)collection_info->signup_id, collection_info->collection_type,
                        XTV_PROP_COLLECTION_MASK, &(collection_type));
                collection_info->collection_type = LPSSIGNUP_ExtractCollectionType(&collection_type);

    	}
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XSignupGetCollectionInfo Status = %d", "Exit"));

    return xstatus;
}
XSTATUS LPS_API_XSignupGetCollectionInfoSecondaryProperties(_in_out_  XTV_COLLECTION_INFO *collection_info)
{
    XSTATUS xstatus             = XSTATUS_ERROR ;
	XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
	XPUSH_CRID			crid = { { 0 } };
    XSIGNUP_LIST_HANDLE xsignup_list_handle =XSIGNUP_LIST_ILLEGAL;
    NDS_TIME nds_time;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupGetCollectionInfoSecondaryProperties", "Entry"));
    LPS_MUTEX_LOCK;

    if(collection_info != NULL && (f_signup_db_ready_state == XSIGNUP_READY))
    {
        if(collection_info->collection_type == XTV_COLLECTION_TYPE_CSER || collection_info->collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE)
        {

           LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
           xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_info->collection_type);

              xstatus = LPSSIGNUP_FindById (xsignup_list_handle, collection_info->signup_id, &signup_handle);
			  if (xstatus == XSTATUS_OK)
			  {
			      xstatus = LPSSIGNUP_GetCrid(&signup_handle,collection_info->collection_type,crid.buf);

				  if (xstatus == XSTATUS_OK)
				  {
                  	  if(collection_info->collection_type == XTV_COLLECTION_TYPE_CSER)
                  	  {
					       sscanf((const char *) crid.buf, "CRID:///CSE/%04hX%04hX%04hX/%05ld/%05ld/%05ld/%05ld",
                              &(collection_info->service.service_id),
                              &(collection_info->service.original_network_id),
                              &(collection_info->service.transport_stream_id),
                              &collection_info->start_time,
                              &collection_info->duration,
                              &collection_info->cser_start_guard_time,
                              &collection_info->cser_end_guard_time);

                           GetUtcNdsCurrentTime(&nds_time);
                           nds_time.mutc = collection_info->start_time;
                           collection_info->start_time = ConvertNdsTimeToTimeStamp(&nds_time);

                  	  	}
                        else if(collection_info->collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE)
                        {
                            sscanf((const char *) crid.buf, "CRID:///MANUAL/%04hX%04hX%04hX/",
								&(collection_info->service.service_id),
								&(collection_info->service.original_network_id),
								&(collection_info->service.transport_stream_id));
                        }
				  }
				  else
				  {
                      LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPS_API_XSignupGetCollectionInfoSecondaryProperties :","[LPSSIGNUP_GetCrid Fails and returns = %d]", xstatus ));
				  }
			  }
			  else
			  {
				   LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPS_API_XSignupGetCollectionInfoSecondaryProperties :","[LPSSIGNUP_FindById Fails and returns = %d]", xstatus ));
			  }
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XSignupGetCollectionInfoSecondaryProperties Status = %d", "Exit"));

    return xstatus;
}

STATUS LPS_API_XSignupGetGroupIdFromSignupId(_in_  XSIGNUP_ID signup_id,
                                             _in_  XTV_COLLECTION_TYPE collection_type,
                                             _out_ ULONG* group_id)
{
    XSTATUS                 xstatus                 = XSTATUS_ERROR;
    STATUS                  status                  = ERROR;
    XSIGNUP_HANDLE          signup_handle           = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE     xsignup_list_handle     = 0;
    XPUSH_CRID              crid                    = {{0}};
    XTV_COLLECTION_TYPE     temp_collection_type    = XTV_COLLECTION_TYPE_NONE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPSSIGNUP_GetGroupIdFromSignupId ", "Entry"));
    LPS_MUTEX_LOCK;

    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);
    xstatus = LPSSIGNUP_FindById(xsignup_list_handle, signup_id, &signup_handle);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetGroupIdFromSignupId: ",
        "LPSSIGNUP_FindById xstatus %d", xstatus));

    if (xstatus == XSTATUS_OK)
    {
        xstatus = LPSSIGNUP_GetPropString(xsignup_list_handle, signup_handle,
                    E_XSIGNUP_PROP_CRID, crid.buf);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetGroupIdFromSignupId: ",
            "LPSSIGNUP_GetPropString xstatus %d", xstatus));

        if (xstatus == XSTATUS_OK)
        {
            status = ExtractGroupIdAndCollectionTypeFromCrid(&crid,
                        group_id, &temp_collection_type);
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupGetGroupIdFromSignupId: ",
        "group_id[%ld] xstatus[%d]", *group_id, xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_XSignupGetGroupIdFromSignupId", "Exit"));
    return status;
}

XBOOL LPS_API_XSignupIsSignupFound(_in_  XSIGNUP_ID signup_id,
                                   _out_ XTV_COLLECTION_TYPE *collection_type)
{
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL is_found = XFALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupIsSignupFound ", "Entry"));
    LPS_MUTEX_LOCK;

    if ((ILLEGAL_XSIGNUP_ID != signup_id)
        && (NULL != collection_type)
        && (XSIGNUP_READY == f_signup_db_ready_state))
    {
        /* Engine having two sepearte signup list handles for xpush and for
         * combination of series and TBR
         * So here checking in those two lists to find the item
         */
        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(
            XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE);
        xstatus = XSIGNUP_FindById (xsignup_list_handle, &signup_handle, signup_id);

        if (XSTATUS_OK != xstatus)
        {
            xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(
                XTV_COLLECTION_TYPE_XPUSH);
            xstatus = XSIGNUP_FindById(xsignup_list_handle, &signup_handle, signup_id);

            if (XSTATUS_OK == xstatus)
            {
                is_found = XTRUE;
                *collection_type = XTV_COLLECTION_TYPE_XPUSH;
            }
        }
        else
        {
            is_found = XTRUE;
            *collection_type = XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupIsSignupFound: ",
        "is_found=%d",is_found));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupIsSignupFound ", "Exit"));
    return is_found;
}

XSTATUS LPS_API_XSignupDeleteAll(_in_ XTV_COLLECTION_TYPE collection_type,
    _in_ XTV_EVENT_CANCEL_OPTION cancel_option, _out_ XSIGNUP_ID *signup_id_list,
    _in_out_ XULONG *num_of_signups)
{
    XSTATUS                xstatus                =    XSTATUS_ERROR;
    XSTATUS                deletion_status        =    XSTATUS_ERROR;
    XSIGNUP_LIST_HANDLE    xsignup_list_handle    =    XSIGNUP_LIST_ILLEGAL;
    XSIGNUP_HANDLE         signup_handle          =    XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_HANDLE         new_signup_handle      =    XSIGNUP_ILLEGAL_HANDLE;
    XULONG list_buffer_size = 0;

    if (f_signup_db_ready_state != XSIGNUP_READY)
    {
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupDeleteAll ", "Entry"));
    LPS_MUTEX_LOCK;

    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);

    /* ULive00675991 we delete the signups by taking signup handle one by one
       after the first signup. Instead of getting the num of signups by calling
       XSIGNUP_GetNumItems(), because it gives only commited items.*/
    xstatus = LPSSIGNUP_FindFirst (xsignup_list_handle, &signup_handle);

    if (xstatus == XSTATUS_OK)
    {
        if (NULL != num_of_signups)
        {
            list_buffer_size = *num_of_signups;
            *num_of_signups = 0;
        }

        /*if first signup found.*/
        while ((xstatus == XSTATUS_OK) && (signup_handle.id != XSIGNUP_ILLEGAL_ID))
        {
            new_signup_handle.id = XSIGNUP_ILLEGAL_ID;
            new_signup_handle.row = XSIGNUP_ILLEGAL_ROW;

            /*Get the next signup handle, before deleting the current signup.*/
            xstatus = LPSSIGNUP_FindNext (xsignup_list_handle, signup_handle,
                        &new_signup_handle);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupDeleteAll ",
                "[LPSSIGNUP_FindNext]: xstatus = %d", xstatus));

            deletion_status = LPSSIGNUP_Delete(collection_type,
                                                    signup_handle, cancel_option);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupDeleteAll ",
                "[LPSSIGNUP_Delete]:signup_handle.id = %d, deletion_status = %D",
                signup_handle.id, deletion_status));

            if (deletion_status != XSTATUS_OK)
            {
                /*failed to delete the signup, we can not proceed to delete all
                  the signups now, because xsignup database internal queue is
                  full and the API LPSSIGNUP_Delete returns
                  E_XPUSHSEQ_SEND_MSG_FAILED.*/
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_XSignupDeleteAll :",
                    "[LPSSIGNUP_Delete]:signup_handle.id = %d, deletion_status = %d",
                    signup_handle.id, deletion_status));
                break;
            }
            else
            {
                if (NULL != num_of_signups)
                {
                    if ((NULL != signup_id_list) && (0 < list_buffer_size))
                    {
                        signup_id_list[*num_of_signups] = signup_handle.id;
                        list_buffer_size--;
                    }
                    (*num_of_signups)++;
                }
            }
            signup_handle = new_signup_handle;
        }
    }
    else
    {

        /*There are no signups in the xsignup database.*/
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupDeleteAll ",
            "[LPSSIGNUP_FindFirst]: xstatus=%d", xstatus));
        deletion_status = XSTATUS_OK;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupDeleteAll :",
        " deletion_status=%d", deletion_status));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupDeleteAll ", "Exit"));

    return deletion_status;
}

/*
 To extract the series name(group name) from the given string. The event name
 is coming in the following format
 [groupname_start_delimiter]<group_name name>[chapternumber_start_delimiter]<chapter_number>[episodename_start_delimiter]<episode name>
*/
XSTATUS LPS_API_XSignupExtractGroupNameFromUTF8EncodedString(_in_  XUCHAR* event_name_string,
                                                             _out_ XUCHAR* group_name,
                                                             _out_ BOOLEAN *  is_group_name_signaled)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupExtractGroupNameFromUTF8EncodedString ", "Entry"));
    LPS_MUTEX_LOCK;

    if (event_name_string != NULL && group_name != NULL)
    {
        xstatus = ExtractSignupGroupNameFromUTF8(event_name_string,
                        0, group_name, is_group_name_signaled);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupExtractGroupNameFromUTF8EncodedString :",
        " return xstatus %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupExtractGroupNameFromUTF8EncodedString ", "Exit"));

    return xstatus;
}

/*
 To extract the chapter number from the given string. The event name
 is coming in the following format
 [groupname_start_delimiter]<group_name name>[chapternumber_start_delimiter]<chapter_number>[episodename_start_delimiter]<episode name>
*/
XSTATUS LPS_API_XSignupExtractChapterNumberFromUTF8EncodedString(_in_  XUCHAR* event_name_string,
                                                                 _out_ XUCHAR* chapter_number)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupExtractChapterNumberFromUTF8EncodedString ", "Entry"));
    LPS_MUTEX_LOCK;

    if (event_name_string != NULL && chapter_number != NULL)
    {
        xstatus = ExtractSignupChapterNumberFromUTF8(event_name_string,
                        0, chapter_number);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupExtractChapterNumberFromUTF8EncodedString :",
        " return xstatus %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupExtractChapterNumberFromUTF8EncodedString ", "Exit"));
    return xstatus;
}

/*
 To extract the episode name from the given string. The event name
 is coming in the following format
 [groupname_start_delimiter]<group_name name>[chapternumber_start_delimiter]<chapter_number>[episodename_start_delimiter]<episode name>
*/
XSTATUS LPS_API_XSignupExtractEpisodeNameFromUTF8EncodedString(_in_  XUCHAR* event_name_string,
                                                               _out_ XUCHAR* episode_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupExtractEpisodeNameFromUTF8EncodedString ", "Entry"));
    LPS_MUTEX_LOCK;

    if (event_name_string != NULL && episode_name != NULL)
    {
        xstatus = ExtractSignupEpisodeNameFromUTF8(event_name_string,
                        0, episode_name);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupExtractEpisodeNameFromUTF8EncodedString :",
        " return xstatus %d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupExtractEpisodeNameFromUTF8EncodedString ", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XSignupGetSignupHandleFromXtvLocator(_in_ LOCATOR *xtv_event_locator, _in_out_ XTV_COLLECTION_TYPE *collection_type, _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_XSignupGetSignupHandleFromXtvLocator ", "Entry"));

    LPS_MUTEX_LOCK;
    xstatus = LPSSIGNUP_GetSignupHandleFromXtvLocator(xtv_event_locator, collection_type, signup_handle);
    LPS_MUTEX_UNLOCK;

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_XSignupGetSignupHandleFromXtvLocator ", "Exit"));

    return xstatus;
}

#ifdef FEATURE_SYNC_AND_GO

#if !defined(XTVSER_FEATURE_EMD_SUPPORT)
XSTATUS LPS_API_XSignupAddTranscode ( _in_ XSIGNUP_ID signup_id,
                                      _in_ XULONG* transcode_profileIDs,
                                      _in_ XUSHORT no_of_profiles,
                                      _in_ XTV_COLLECTION_TYPE collection_type,
                                      _in_ E_XSIGNUP_ADD_ACTION action )
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XSignupAddTranscode ", "Entry"));

    LPS_MUTEX_LOCK;

    if ((f_signup_db_ready_state == XSIGNUP_READY) &&
        (transcode_profileIDs != NULL) &&
        (ILLEGAL_XSIGNUP_ID != signup_id))
    {
        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);
        if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
        {
            xstatus = LPSSIGNUP_FindById (xsignup_list_handle, signup_id,
                &signup_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = LPSSIGNUP_AddTranscode ( xsignup_list_handle,
                                                   signup_handle,
                                                   transcode_profileIDs,
                                                   no_of_profiles,
                                                   action);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,              \
                        "LPS_API_XSignupAddTranscode:",                        \
                        "LPSSIGNUP_AddTranscode xstatus[%d]", xstatus));
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,                 \
                        "LPS_API_XSignupAddTranscode: ",                       \
                        "signup_id is not valid!!"));
            }
            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,                     \
                "LPS_API_XSignupAddTranscode: ",                               \
                "Error on signupDB lock !!"));                                 \
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,                         \
            "LPS_API_XSignupAddTranscode: ",                                   \
            "Invalid state/input params are not valid!! "                      \
            "f_signup_db_ready_state[%d], transcode_profileIDs[0x%x],"         \
            "signup_id[%ld]",f_signup_db_ready_state,                          \
            transcode_profileIDs,signup_id));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,                          \
        "LPS_API_XSignupAddTranscode:", "xstatus[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,                          \
        " LPS_API_XSignupAddTranscode ", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XSignupDeleteTranscode ( _in_ XSIGNUP_ID signup_id,
                                         _in_ XULONG* transcode_profileIDs,
                                         _in_ XUSHORT no_of_profiles,
                                         _in_ XTV_COLLECTION_TYPE collection_type,
                                         _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option)

{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG  signup_del_type = XTV_EVENT_CANCEL_OPTION_NONE;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XSignupDeleteTranscode ", "Entry"));
    LPS_MUTEX_LOCK;

    if ((f_signup_db_ready_state == XSIGNUP_READY) &&
        (transcode_profileIDs != NULL) &&
        (ILLEGAL_XSIGNUP_ID != signup_id))
    {
        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);
        if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
        {
            xstatus = LPSSIGNUP_FindById (xsignup_list_handle, signup_id, &signup_handle);
            if(xstatus == XSTATUS_OK)
            {
                switch (cancel_option)
                {
                    case XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE:
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_XSignupDeleteTranscode :",
                            "[XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE]"));

                        signup_del_type = E_XSIGNUP_DELETION_ACTION_TRANSCODE_ALL;
                        break;

                    case XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_XSignupDeleteTranscode ",
                            "[XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED]"));

                        signup_del_type = E_XSIGNUP_DELETION_ACTION_TRANSCODE_BOOKED;
                        break;

                    default:
                        xstatus = XSTATUS_ERROR;
                        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                            "LPS_API_XSignupDeleteTranscode ",
                            "[ Unknown cancel_option = %d ]",cancel_option));
                        break;
                }

                if (xstatus == XSTATUS_OK)
                {
                    xstatus = LPSSIGNUP_SetPropNumber(xsignup_list_handle, signup_handle,
                    E_XSIGNUP_PROP_DELETION_ACTION, signup_del_type);

                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,          \
                            "LPS_API_XSignupDeleteTranscode:",                 \
                            "LPSSIGNUP_SetPropNumber xstatus[%d]", xstatus));

                    if (xstatus == XSTATUS_OK)
                    {
                        xstatus = LPSSIGNUP_DeleteTranscode (xsignup_list_handle,
                            signup_handle,transcode_profileIDs,no_of_profiles);

                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,      \
                            "LPS_API_XSignupDeleteTranscode:",                 \
                            "LPSSIGNUP_DeleteTranscode xstatus[%d]", xstatus));
                    }
                }
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "LPS_API_XSignupDeleteTranscode: ",
                        "signup_id is not valid!!"));
            }
            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "LPS_API_XSignupDeleteTranscode: ",
                "Error on signupDB lock !!"));
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,                         \
            "LPS_API_XSignupDeleteTranscode: ",                                \
            "Invalid state/input params are not valid!! "                      \
            "f_signup_db_ready_state[%d], transcode_profileIDs[0x%x],"         \
            "signup_id[%ld]",f_signup_db_ready_state,                          \
            transcode_profileIDs,signup_id));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XSignupDeleteTranscode :","return xstatus[%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " LPS_API_XSignupDeleteTranscode ", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XSignupGetTranscodeProfiles (_in_ XSIGNUP_ID signup_id,
                                             _in_ XTV_COLLECTION_TYPE collection_type,
                                             _out_ XULONG* transcode_profileIDs,
                                             _out_ XUSHORT* no_of_profiles)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XSignupGetTranscodeProfiles ", "Entry"));

    LPS_MUTEX_LOCK;

    if ((f_signup_db_ready_state == XSIGNUP_READY) &&
        (transcode_profileIDs != NULL) && (no_of_profiles != NULL))
    {
        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);
        if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
        {
            xstatus = LPSSIGNUP_FindById (xsignup_list_handle, signup_id,
                &signup_handle);
            if(xstatus == XSTATUS_OK)
            {
                xstatus = LPSSIGNUP_GetTranscodeProfiles ( xsignup_list_handle,
                                                   signup_handle,
                                                   transcode_profileIDs,
                                                   no_of_profiles);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,              \
                        "LPS_API_XSignupGetTranscodeProfiles:",                        \
                        "LPSSIGNUP_GetTranscodeProfiles xstatus[%d]", xstatus));
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,                 \
                        "LPS_API_XSignupGetTranscodeProfiles: ",                       \
                        "signup_id is not valid!!"));
            }
            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,                     \
                "LPS_API_XSignupGetTranscodeProfiles: ",                               \
                "Error on signupDB lock !!"));                                 \
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,                         \
            "LPS_API_XSignupGetTranscodeProfiles: ",                                   \
            "Invalid state/input params are not valid!! "                      \
            "f_signup_db_ready_state[%d], transcode_profileIDs[0x%x],"         \
            "signup_id[%ld]",f_signup_db_ready_state,                          \
            transcode_profileIDs,signup_id));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,                          \
        "LPS_API_XSignupGetTranscodeProfiles:", "xstatus[%d]", xstatus));
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,                          \
        " LPS_API_XSignupGetTranscodeProfiles ", "Exit"));
    return xstatus;
}

#endif /* !XTVSER_FEATURE_EMD_SUPPORT */

#if defined(FEATURE_SERIES_TRANSCODE_SUPPORT) && defined(XTVSER_FEATURE_EMD_SUPPORT)
XSTATUS LPS_API_GetSeriesTranscodeSignupId(
                                            _in_ XULONG transcode_id,
                                            _out_ XSIGNUP_ID *trans_signup_id)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    DBP_CONTENT_REQUEST  content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT   content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property   = INITIALIZE_DBP_CONTENT_PROPERTY;
    EMD_PLANNER_PROP     pvr_property_id[] = { EMD_TRANSCODE_PROP_TRANSCODE_SIGNUP_ID };
    DP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[] = { INITIALIZE_DBP_CONTENT_RES_PROP_VALUE };

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetSeriesTranscodeSignupId ", "Entry"));

    LPS_MUTEX_LOCK;

    content_request.db_type = PVRDB_DB_TYPE_TRANSCODE;
    content_request.filter_content.content_property = &ppvr_property;
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_property_id[0];
    content_request.num_of_req_results = 1U;
    content_result.content_res_props = &ppvr_result_prop[0];

    DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
         EMD_TRANSCODE_PROP_TRANSCODEID,
        transcode_id, content_request.filter_content.num_of_properties);

    DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
         EMD_TRANSCODE_PROP_IS_LINKED_TO_SERIES_TRANSCODE,
        TRUE, content_request.filter_content.num_of_properties);

    DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
        (ULONG *)trans_signup_id, content_request.content_req_prop.num_props);

    if (SYSTEM_STATUS_IS_OK (DBP_GetContent(&content_request,&content_result)))
    {
        LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,   \
            "LPS_API_GetSeriesTranscodeSignupId:",\
            "DBP_GetContent success : transcode_id[%ld] trans_signup_id[%ld]", transcode_id, *trans_signup_id));
        xstatus = XSTATUS_OK;
    }

    LPS_MUTEX_UNLOCK;

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_API_GetSeriesTranscodeSignupId ", "Exit"));

    return xstatus;
}

XSTATUS LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags(
                        _in_ ULONG trans_signup_id,
                        _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option)
{
    XSTATUS xstatus = XSTATUS_OK;
    SYSTEM_STATUS sstatus  = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property   = INITIALIZE_DBP_CONTENT_PROPERTY;
    ULONG                       transcode_signup_id = DBP_INVALID_PROGRAM_ID;
    DBP_SERIES_TRANSCODE_FLAGS  transcode_signup_flags = DBP_SERIES_TRANSCODE_FLAGS_UNDEF;
    EMD_PLANNER_PROP            pvr_property_id[] = {
                                                        EMD_TRANS_SIGNUP_PROP_TRANS_ID,
                                                        EMD_TRANS_SIGNUP_PROP_FLAGS
                                                    };
    DP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[] = {
                                                        INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                        INITIALIZE_DBP_CONTENT_RES_PROP_VALUE
                                                    };

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags", "Entry"));

    content_result.content_res_props = &ppvr_result_prop[0];

    content_request.db_type = PVRDB_DB_TYPE_TRANS_SIGNUP;
    content_request.filter_content.content_property = &ppvr_property;
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_property_id[0];
    content_request.num_of_req_results = 1U;
    content_result.content_res_props = &ppvr_result_prop[0];

    DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
        EMD_TRANS_SIGNUP_PROP_TRANS_ID,
        trans_signup_id, content_request.filter_content.num_of_properties);

    DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &transcode_signup_id,
        content_request.content_req_prop.num_props);
    DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, (ULONG *)&transcode_signup_flags,
        content_request.content_req_prop.num_props);

    if (DP_API_STATUS_OK != (sstatus = DBP_GetContent(&content_request,&content_result)))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags :",
              "DBP_GetContent failed"));

        xstatus = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sstatus);
    }

    if (XSTATUS_OK == xstatus)
    {
        if (transcode_signup_id == DBP_INVALID_PROGRAM_ID)
        {
            xstatus = XCATALOG_WARN_DIDNT_FIND_BY_ID;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags :",
                  " trans signup id doesnt exist xstatus[%lu] ",xstatus));
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags :",
            "transcode_signup_id = %ld,transcode_signup_flags = %d",transcode_signup_id,transcode_signup_flags));

            if (transcode_signup_flags &
                (DBP_SERIES_TRANSCODE_FLAGS_PRO_DELETE | DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL))
            {
                xstatus = XCATALOG_WARN_DIDNT_FIND_BY_ID;
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags :",
                      " already set for deletion xstatus[%lu] ",xstatus));
            }
            else
            {
                xstatus = SetDeleteActionForSeriesTranscodeDeletion(
                    trans_signup_id, cancel_option);
            }
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPSSIGNUP_UpdateSeriesTranscodeDeletionFlags", "Exit"));
    return xstatus;
}

static XSTATUS SetDeleteActionForSeriesTranscodeDeletion(
                        _in_ ULONG trans_signup_id,
                        _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option)
{
    XSTATUS status = XSTATUS_OK;
    SYSTEM_STATUS           sstatus         = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     temp_filter_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     temp_update_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_SERIES_TRANSCODE_FLAGS deletion_flag = DBP_SERIES_TRANSCODE_FLAGS_UNDEF;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SetDeleteActionForSeriesTranscodeDeletion", "Entry"));

    if (cancel_option == XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE)
    {
        deletion_flag = DBP_SERIES_TRANSCODE_FLAGS_DELETE_ALL ;
    }
    else if (cancel_option == XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED)
    {
        deletion_flag = DBP_SERIES_TRANSCODE_FLAGS_DELETE_SIGNUP_RETAIN_TRANSCODED;
    }
    deletion_flag |= DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL;

    temp_filter_element.content_property = &filter_prop[0];
    DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_TRANS_SIGNUP_PROP_TRANS_ID,
        trans_signup_id, temp_filter_element.num_of_properties);

    temp_update_element.content_property = &update_prop[0];
    DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_TRANS_SIGNUP_PROP_FLAGS,
        deletion_flag, temp_update_element.num_of_properties);

    /* set delete option in trans signup db's flags field */
    if(DP_API_STATUS_OK != (sstatus = DP_DB_UpdateContent(PVRDB_DB_TYPE_TRANS_SIGNUP,
                             &temp_filter_element,
                             &temp_update_element,1)))
    {
        status = (XSTATUS)DP_DB_MapSystemStatusToXstatus(sstatus);
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "DP_DB_UpdateContent failed, sstatus [%d] xstatus[%lu]",sstatus,status));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SetDeleteActionForSeriesTranscodeDeletion", "Exit"));
    return status;
}

#endif /* XTVSER_FEATURE_EMD_SUPPORT && FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif /* FEATURE_SYNC_AND_GO  */

/*******************************************************************************************
                                INERNAL ENGINE FUNCTIONS
 *****************************************************************************************/

XSIGNUP_LIST_HANDLE LPSSIGNUP_GetFilterSignupListHandle(_in_ XTV_COLLECTION_TYPE collection_type)
{
    XSIGNUP_LIST_HANDLE     xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;

    if(( collection_type == XTV_COLLECTION_TYPE_SERIES) ||
        (collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE) ||
        (collection_type == XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE)
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
			|| (collection_type == XTV_COLLECTION_TYPE_CSER)

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
		)
    {
        xsignup_list_handle         =   f_prioritizer_xsignup_list_handle;
    }
#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
    else if(collection_type == XTV_COLLECTION_TYPE_XPUSH)
    {
        xsignup_list_handle         =   f_non_exp_xsignup_list_handle;
    }
    #endif
    return xsignup_list_handle;
}

STATUS LPSSIGNUP_Handler(_in_ void *payload, _in_ BOOLEAN is_propagate)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSSIGNUP_Handler ",
        "got AP_EV_XSIGNUP_NOTIFY_DB_READY"));
    OpenSignupHandle();
    return OK;
}

XSTATUS LPSSIGNUP_Init(void)
{
    XSTATUS xstatus = XSTATUS_OK;

    xstatus|=XSIGNUP_SetReadyFunc(LPSEVENT_SignupDBReadyClbk);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_Init :",
        " XSIGNUP_SetReadyFunc xstatus=%d",xstatus));
    xstatus |=OpenSignupHandle();
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_Init :",
        " OpenSignupHandle xstatus=%d",xstatus));
    if((xstatus & W_XSIGNUP_NOT_READY_YET) == W_XSIGNUP_NOT_READY_YET)
    {
        /*signup is still not ready waiting for TOT/TDT */
        xstatus =XSTATUS_OK;
    }

 /*This call back is not registered as event properties will get set when program added notification recieved.*/

/*xstatus |=XSIGNUP_SetServiceInfoFunc(XTVMANREC_GetServiceInformationClbk);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " XSIGNUP_SetServiceInfoFunc xstatus=%d",xstatus));*/

    return xstatus;
}

XSTATUS LPSSIGNUP_DeInit(void)
{
    XSTATUS xstatus =XSTATUS_ERROR;

    f_signup_db_ready_state = XSIGNUP_READY_ACTION_PENDING;
    xstatus =LPSSIGNUP_Close(f_prioritizer_xsignup_list_handle);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_DeInit :",
        " LPSSIGNUP_Close  f_prioritizer_xsignup_list_handle xstatus=%d", xstatus));

#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
    xstatus |=LPSSIGNUP_Close(f_non_exp_xsignup_list_handle);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_DeInit :",
        " XSIGNUP_Close f_non_exp_xsignup_list_handle xstatus=%d", xstatus));
#endif

    return xstatus;
}

XSTATUS LPSSIGNUP_LockXSignupDB(_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    XSTATUS     xstatus     = XSTATUS_ERROR         ;

    xstatus = XSIGNUP_LockDB(signup_list_handle);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_LockXSignupDB :",
        " XSIGNUP_LockDB xstatus=%d",xstatus));
    return xstatus;
}
XSTATUS LPSSIGNUP_UNLockXSignupDB(_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    XSTATUS     xstatus     = XSTATUS_ERROR         ;

    xstatus = XSIGNUP_UnlockDB(signup_list_handle);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_UNLockXSignupDB :",
        " XSIGNUP_UnlockDB xstatus=%d",xstatus));
    return xstatus;
}

XSTATUS LPSSIGNUP_GetSignupHandleFromGroupId(_in_ XTV_COLLECTION_TYPE collection_type,
    _in_ ULONG group_id, _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;
    XPUSH_CRID          crid            = {{0}};

    switch(collection_type)
    {
        case XTV_COLLECTION_TYPE_SERIES:
            LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
            break;
        #ifdef FEATURE_XPUSH
        case XTV_COLLECTION_TYPE_XPUSH:
                break;
        #endif
        default:
            break;
    }

    signup_list_handle  = LPSSIGNUP_GetFilterSignupListHandle(collection_type);

    xstatus             = CreateCrid(&crid, group_id,collection_type);

    if(xstatus == XSTATUS_OK && signup_list_handle != XSIGNUP_LIST_ILLEGAL)
    {
        xstatus = LPSSIGNUP_FindByCrid (signup_list_handle, signup_handle, &crid);
    }
    return xstatus;
}

/* Get the total active signups in the Series/Manual(User Quota) signup list handle. */
XSTATUS LPSSIGNUP_GetNumberOfActiveSignups(_out_ XULONG *total_active_signups)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    if((f_signup_db_ready_state == XSIGNUP_READY) && (total_active_signups != NULL))
    {
        *total_active_signups = 0;
        FindActiveSignupsFromSignupList(XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE, total_active_signups);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSSIGNUP_GetNumberOfActiveSignups ",
        "FindActiveSignupsFromSignupList Active No of signups = %d",*total_active_signups));

        xstatus = XSTATUS_OK;
    }

    return xstatus;
}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/* Get the total Prime active signups from signup list handle. */
XSTATUS LPSSIGNUP_GetNumberOfCSRActiveSignups(_out_ XULONG *total_active_signups)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    if((f_signup_db_ready_state == XSIGNUP_READY) && (total_active_signups != NULL))
    {
        *total_active_signups = 0;
        FindActiveSignupsFromSignupList(XTV_COLLECTION_TYPE_CSER, total_active_signups);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSSIGNUP_GetNumberOfPrimeActiveSignups ",
        "FindActiveSignupsFromSignupList Active No of signups = %d",*total_active_signups));
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}
#endif
XSTATUS LPSSIGNUP_Delete(_in_ XTV_COLLECTION_TYPE collection_type ,
    _in_ XSIGNUP_HANDLE signup_handle, _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS                     xstatus          = XSTATUS_ERROR;
    E_XSIGNUP_DELETION_ACTION   signup_del_type  = E_XSIGNUP_DELETION_ACTION_NONE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle =XSIGNUP_LIST_ILLEGAL;

    switch (cancel_option)
    {
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
            signup_del_type = E_XSIGNUP_DELETION_ACTION_BOOKED;
            break;

        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
            signup_del_type = E_XSIGNUP_DELETION_ACTION_ALL;
            break;
            default:
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSSIGNUP_Delete :",
                " Unknown cancel_option = %ul\n", cancel_option));
            break;
    }

    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);
    xstatus = LPSSIGNUP_SetPropNumber(xsignup_list_handle, signup_handle,
            E_XSIGNUP_PROP_DELETION_ACTION, signup_del_type);

    /* Delete the sign up */
    if (xstatus == XSTATUS_OK)
    {
         xstatus = LPSSIGNUP_CommitDeleteItem(xsignup_list_handle,
                                           signup_handle);
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_Delete :",
            "[LPSSIGNUP_CommitDeleteItem]: xstatus =%d",xstatus));
    }
    else
    {
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_Delete :",
            "[LPSSIGNUP_SetPropNumber]: xstatus =%d",xstatus));
    }
    return xstatus;
}

XTV_COLLECTION_TYPE LPSSIGNUP_ExtractCollectionType( _in_ XULONG *signup_prop_type )
{
    XTV_COLLECTION_TYPE collection_type =XTV_COLLECTION_TYPE_NONE;

    if ( *signup_prop_type & F_XBOOKING_TYPE_SERIES )
    {
        collection_type = XTV_COLLECTION_TYPE_SERIES;
    }
#ifdef FEATURE_XPUSH
    else if ( *signup_prop_type & F_XBOOKING_TYPE_PUSH )
    {
        collection_type = XTV_COLLECTION_TYPE_XPUSH;
    }
#endif
    else if ( *signup_prop_type & F_XBOOKING_TYPE_RECURRING )
    {
        collection_type = XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE;
    }

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	else if ( *signup_prop_type & F_XBOOKING_TYPE_CSER)
	{
		 collection_type = XTV_COLLECTION_TYPE_CSER;
	}
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_ExtractCollectionType: ",
        "collection_type=%d",collection_type));
    return collection_type;
}

XSTATUS LPSSIGNUP_GetCrid(XSIGNUP_HANDLE *signup_handle, _in_ XTV_COLLECTION_TYPE collection_type, _out_ XSTRING crid)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;

    if(crid != NULL  && signup_handle != NULL)
    {
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);
        xstatus =  LPSSIGNUP_GetPropString(xsignup_list_handle, *signup_handle, E_XSIGNUP_PROP_CRID, crid);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_GetCrid :",
            " LPSSIGNUP_GetPropString xstatus=%d",xstatus));
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_GetCrid :",
            "crid xstatus=%d signup_handle=%d",crid,signup_handle));
    }

    return xstatus;
}

/* To extract the series name(group name) from the given string. The event name is transmitted in the
following formats <Language prefix>0x8C<series name><b>0x8D<chapter number>0x8E<episode name> */
XSTATUS LPSSIGNUP_ExtractGroupName(XUCHAR* event_name_string, XBOOL copy_default_group_name,
                                   XUCHAR* signup_name)
{
    USHORT event_name_index = 0;
    USHORT signup_index = 0;
    USHORT lang_pref_len = 0;
    XBOOL is_unicode = XFALSE;
    XBOOL is_utf8 = XFALSE;
    XSTATUS xstatus = XSTATUS_ERROR;

    if (event_name_string != NULL && signup_name != NULL)
    {
        if (IsLanguagePrefix(event_name_string[event_name_index], &is_unicode, &lang_pref_len, &is_utf8))
        {
            while (signup_index < lang_pref_len)
            {
                signup_name[signup_index] = event_name_string[event_name_index];
                signup_index++;
                event_name_index++;
            }
        }

        if (is_utf8)
        {
            xstatus = ExtractSignupGroupNameFromUTF8(event_name_string, event_name_index,
                                &signup_name[signup_index], NULL);
        }
        else
        {
            xstatus = ExtractSignupGroupName(event_name_string, event_name_index, &signup_name[signup_index], is_unicode, copy_default_group_name);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSSIGNUP_ExtractGroupName: ",
            "return xstatus %d",xstatus));
    }

    return xstatus;
}

/* To extract the chapter name(episode number) from the given string. The event name is transmitted in the
following formats <Language prefix>0x8C<series name>0x8D<chapter number>0x8E<episode name> */
XSTATUS LPSSIGNUP_ExtractEventChapterNumber(XUCHAR* event_name_string,
                                            XUCHAR* chapter_number)
{
    USHORT event_name_index = 0;
    USHORT chapter_index = 0;
    USHORT lang_pref_len = 0;
    XBOOL is_unicode = XFALSE;
    XBOOL is_utf8 = XFALSE;
    XSTATUS xstatus = XSTATUS_ERROR;

    if (event_name_string != NULL && chapter_number != NULL)
    {
        if (IsLanguagePrefix(event_name_string[event_name_index], &is_unicode, &lang_pref_len, &is_utf8))
        {
            while (chapter_index < lang_pref_len)
            {
                chapter_number[chapter_index] = event_name_string[event_name_index];
                chapter_index++;
                event_name_index++;
            }
        }
        if (is_utf8)
        {
            xstatus = ExtractSignupChapterNumberFromUTF8(event_name_string, event_name_index,
                            &chapter_number[chapter_index]);
        }
        else
        {
            xstatus = ExtractSignupEventChapterNumber(event_name_string,event_name_index, &chapter_number[chapter_index], is_unicode);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSSIGNUP_ExtractEventChapterNumber: ",
            "return xstatus %d",xstatus));
    }

    return xstatus;
}

/* To extract the episode name(event name) from the given string. The event name is transmitted in the
following formats <Language prefix>0x8C<series name><b>0x8D<chapter number>0x8E<episode name> */
XSTATUS LPSSIGNUP_ExtractEventName(_in_ XUCHAR* event_name_string,
                                   _out_ XUCHAR* event_name)
{
    USHORT event_name_index = 0;
    USHORT evt_index = 0;
    USHORT lang_pref_len = 0;
    XBOOL is_unicode = XFALSE;
    XBOOL is_utf8 = XFALSE;
    XSTATUS xstatus = XSTATUS_ERROR;

    if (event_name_string != NULL && event_name != NULL)
    {
        if (IsLanguagePrefix(event_name_string[event_name_index], &is_unicode, &lang_pref_len, &is_utf8))
        {
            while (evt_index < lang_pref_len)
            {
                event_name[evt_index] = event_name_string[event_name_index];
                evt_index++;
                event_name_index++;
            }
        }
        if (is_utf8)
        {
            xstatus = ExtractSignupEpisodeNameFromUTF8(event_name_string, event_name_index,
                            &event_name[evt_index]);
        }
        else
        {
            xstatus = ExtractSignupEventName(event_name_string, event_name_index,&event_name[evt_index], is_unicode);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSSIGNUP_ExtractEventName: ",
            "return xstatus %d",xstatus));
    }

    return xstatus;
}

XSIGNUP_LIST_HANDLE LPSSIGNUP_GetCleanPrioritizerSignupListHandle(void)
{
    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(f_prioritizer_xsignup_list_handle))
    {
        XSIGNUP_Cleanup (f_prioritizer_xsignup_list_handle); /* Remove temporary sign ups */
        LPSSIGNUP_UNLockXSignupDB(f_prioritizer_xsignup_list_handle);
    }

    return (f_prioritizer_xsignup_list_handle);
}

/*

XSTATUS
    LPSSIGNUP_SetProperty(XSIGNUP_ID signup_id, E_EXT_XSIGNUP_PROP signup_property, XULONG val)
    {
        XSTATUS         xstatus         = XSTATUS_ERROR;
        XSIGNUP_HANDLE  signup_handle   = XSIGNUP_ILLEGAL_HANDLE;

        if(f_signup_db_ready_state == XSIGNUP_READY)
        {
            xstatus = XSIGNUP_FindById (f_prioritizer_xsignup_list_handle,  &signup_handle, signup_id);
        }
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XSIGNUP_SetPropNumber(f_prioritizer_xsignup_list_handle, signup_handle, signup_property, val);
        }
        return xstatus;
    }

XSTATUS
    LPSSIGNUP_GetProperty(XSIGNUP_ID signup_id, E_EXT_XSIGNUP_PROP signup_property, XULONG* val)
    {
        XSTATUS         xstatus         = XSTATUS_ERROR;
        XSIGNUP_HANDLE  signup_handle   = XSIGNUP_ILLEGAL_HANDLE;

        if(f_signup_db_ready_state == XSIGNUP_READY)
        {
            xstatus = XSIGNUP_FindById (f_prioritizer_xsignup_list_handle,  &signup_handle, signup_id);
        }
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XSIGNUP_GetPropNumber(f_prioritizer_xsignup_list_handle, signup_handle, signup_property, val);
        }
        return xstatus;
    }
    */

/* NEW FUNCTIONS */
#ifdef FEATURE_PPVR_SUPPORT
XSTATUS  LPSSIGNUP_GetNumItems(_in_ XTV_COLLECTION_TYPE coll_type,
                                _out_ ULONG *num_of_signup)
{
    DBP_CONTENT_REQUEST_RESULT req_res = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_REQUEST        request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT         result = INITIALIZE_DBP_CONTENT_RESULT;
    XUCHAR filter_str[LPS_XFILTER_LIST_SQL_STR_LEN] = {0};
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_DP_FILTER_AppendCollectionType(coll_type, filter_str);
    request.db_type = PVRDB_DB_TYPE_SIGNUP;
    req_res.request = &request;
    req_res.result = &result;
    req_res.request->filter_str = filter_str;

    xstatus = SYSTEM_STATUS_TO_XSTATUS(DBP_GetContentCountEx(&req_res));
    *num_of_signup = req_res.result->total_available_results;
    return xstatus;
}
#else
XSTATUS  LPSSIGNUP_GetNumItems(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _out_ ULONG *num_of_signup)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_GetNumItems (xsignup_list_handle, num_of_signup);
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}
#endif

XSTATUS  LPSSIGNUP_GetPropString(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
                    _in_ E_EXT_XSIGNUP_PROP signup_property, _out_ XSTRING series_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (NULL != series_name)
    {
        xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus =  XSIGNUP_GetPropString(xsignup_list_handle, signup_handle, signup_property, series_name);

            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }

    return xstatus;
}

XSTATUS  LPSSIGNUP_SetPropString(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
                    _in_ E_EXT_XSIGNUP_PROP signup_property, _in_ XSTRING series_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (NULL != series_name)
    {
        xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus =  XSIGNUP_SetPropString(xsignup_list_handle, signup_handle, signup_property, series_name);

            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_GetPropNumber(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
    _in_ E_EXT_XSIGNUP_PROP signup_property, _out_ XULONG *value)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(NULL != value)
    {
        xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus = XSIGNUP_GetPropNumber(xsignup_list_handle, signup_handle, signup_property, value);
            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_SetPropNumber(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
            _in_ E_EXT_XSIGNUP_PROP signup_property, _in_ XULONG value)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_SetPropNumber(xsignup_list_handle, signup_handle, signup_property, value);

        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_SetPropBool(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
            _in_ E_EXT_XSIGNUP_PROP signup_property, _in_ XBOOL value)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_SetPropBool(xsignup_list_handle, signup_handle,signup_property, value);

        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_GetPropBool(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
            _in_ E_EXT_XSIGNUP_PROP signup_property, _out_ XBOOL* value)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_GetPropBool(xsignup_list_handle, signup_handle,signup_property, value);

        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_FilterSortType(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                 _in_ ULONG filter_type, _in_ XSIGNUP_SORT_FUNC_TYPE sort_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus  =  XSIGNUP_FilterSortType(xsignup_list_handle, filter_type, sort_type);
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_FindByCrid(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                        _out_ XSIGNUP_HANDLE *signup_handle, _in_ XPUSH_CRID *xpush_crid)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if((NULL != xpush_crid) && (NULL != signup_handle))
    {
        xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus = XSIGNUP_FindByCrid (xsignup_list_handle, signup_handle, xpush_crid);
            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }

    return xstatus;
}


XSTATUS LPSSIGNUP_FindById(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                    _in_ XSIGNUP_ID signup_id, _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(NULL != signup_handle)
    {
        xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus = XSIGNUP_FindById(xsignup_list_handle, signup_handle, signup_id);
            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_FindNext(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                        _in_ XSIGNUP_HANDLE signup_handle,_out_ XSIGNUP_HANDLE *new_signup_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(NULL != new_signup_handle)
    {
        xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus = XSIGNUP_FindNext (xsignup_list_handle, signup_handle, new_signup_handle);

            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_FindFirst(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                        _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(NULL != signup_handle)
    {
        xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus = XSIGNUP_FindFirst (xsignup_list_handle, signup_handle);

            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_CommitDeleteItem(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XSIGNUP_HANDLE signup_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
         xstatus = XSIGNUP_CommitDeleteItem(xsignup_list_handle, signup_handle);
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_CommitDeleteItemEx(_in_ LOCATOR *group_locator,
    _in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
    _in_ XCHAR * xbuffer_str,
    _in_ E_XSIGNUP_DELETION_ACTION signup_del_type,
    _in_ XBOOL is_explicit)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        memcpy(&f_group_locator_in_cancel, group_locator, sizeof(LOCATOR));
        xstatus = XSIGNUP_CommitDeleteItemEx(xbuffer_str, signup_del_type, is_explicit, (void *)&f_group_locator_in_cancel);
        if (xstatus == XSTATUS_ASYNCHRONOUS)
        {
            xstatus = XSTATUS_OK;
        }
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_Add(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                    _in_out_ XPUSH_CRID *crid, _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if((NULL != signup_handle) && (NULL != crid))
    {
        xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus = XSIGNUP_Add (xsignup_list_handle, crid, signup_handle);

            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_StartProcess(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                               _in_ XSIGNUP_HANDLE signup_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_StartProcess (xsignup_list_handle, signup_handle);
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_FinishProcess(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                        _in_ XSIGNUP_HANDLE signup_handle, _in_ XBOOL val)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_FinishProcess (xsignup_list_handle, signup_handle, val);
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_OverrideBooking(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XCATHANDLE cat_handle,
                                  _in_ XSIGNUP_HANDLE signup_handle, _in_ XPROGHANDLE prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_OverrideBooking(xsignup_list_handle, cat_handle, signup_handle, prog_handle);
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_PropagateProperty(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XCATHANDLE cat_handle,
                                    _in_ XSIGNUP_HANDLE signup_handle, _in_ E_EXT_XSIGNUP_PROP  prop_num)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_PropagateProperty(xsignup_list_handle, cat_handle, signup_handle, prop_num);
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_PropagatePropertyEx(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle, _in_ XCHAR *handle_buffer,
    _in_  XCHAR *prop_name_value, _in_ XBOOL consider_explicit_bookings,
    _in_ XUSHORT typeof_events )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_PropagatePropertyEx(handle_buffer,
            prop_name_value, consider_explicit_bookings, typeof_events);
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }
    return xstatus;
}

XSTATUS LPSSIGNUP_Open(_in_ XSTRING list_handle_name, _out_ XSIGNUP_LIST_HANDLE *xsignup_list_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(XSIGNUP_LIST_ILLEGAL);

    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_Open(xsignup_list_handle, list_handle_name);
        LPSSIGNUP_UNLockXSignupDB(XSIGNUP_LIST_ILLEGAL);
    }

    return xstatus;
}

XSTATUS LPSSIGNUP_Close(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(XSIGNUP_LIST_ILLEGAL);

    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_Close(xsignup_list_handle);
        LPSSIGNUP_UNLockXSignupDB(XSIGNUP_LIST_ILLEGAL);
    }

    return xstatus;
}
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
XSTATUS LPSSIGNUP_GetXEventLoc(_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                     _in_ XSIGNUP_HANDLE signup_handle, _out_ XLOCATOR_EVENT * service_ref)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    if(NULL != service_ref)
    {
        xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
        if (XSTATUS_OK == xstatus)
        {
            xstatus = XSIGNUP_GetServiceRefFromSignup (xsignup_list_handle, signup_handle, service_ref );
            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }
    return xstatus;
}
#endif
STATUS LPSSIGNUP_InitGlobals(void)
{
    STATUS status = ERROR;
    SERIES_DELIMITERS series_delimiters = {0,};

    status = CLIENT_GetSeriesDelimeter(&series_delimiters);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_InitGlobals: ",
        "CLIENT_GetSeriesDelimeter status[%d]"
                "delimiters[0x%x 0x%x 0x%x]: ", status,
                        series_delimiters.group_name,
                        series_delimiters.chapter_number,
                        series_delimiters.episode_name));
    if (status == OK)
    {
        if (series_delimiters.group_name)
        {
            ConvertDelimiterToUTF8(series_delimiters.group_name,
                &f_utf8_delimiters.group_name);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_InitGlobals: ",
                "UTF8 converted group delimiter [0x%x] ", f_utf8_delimiters.group_name));
        }

        if (series_delimiters.chapter_number)
        {
            ConvertDelimiterToUTF8(series_delimiters.chapter_number,
                &f_utf8_delimiters.chapter_number);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_InitGlobals: ",
                "UTF8 converted chapter delimiter [0x%x] ", f_utf8_delimiters.chapter_number));
        }

        if (series_delimiters.episode_name)
        {
            ConvertDelimiterToUTF8(series_delimiters.episode_name,
                &f_utf8_delimiters.episode_name);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_InitGlobals: ",
                "UTF8 converted episode delimiter [0x%x] ", f_utf8_delimiters.episode_name));
        }
    }
    else
    {
        /* TODO: Get the UTF8 delimiters for the default delimiters. */
    }

    return status;
}

XSTATUS LPSSIGNUP_GetSignUpDBState(void)
{
    return f_signup_db_ready_state;
}


#if defined(FEATURE_SYNC_AND_GO) && !defined(XTVSER_FEATURE_EMD_SUPPORT)
/** The given sign up marked as transcode and add the given profies to the
    transcode signup **/
XSTATUS LPSSIGNUP_AddTranscode ( _in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                 _in_ XSIGNUP_HANDLE signup_handle,
                                 _in_ XULONG* transcode_profileIDs,
                                 _in_ XUSHORT no_of_profiles,
                                 _in_ E_XSIGNUP_ADD_ACTION action)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_AddTranscode ( xsignup_list_handle,
                                         signup_handle,
                                         transcode_profileIDs,
                                         no_of_profiles,
                                         action);

        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}

/** Delete the given profies from the transcode signup and transcode signup
    itself is deleted if no more profiles exist **/
XSTATUS LPSSIGNUP_DeleteTranscode ( _in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                    _in_ XSIGNUP_HANDLE signup_handle,
                                    _in_ XULONG* transcode_profileIDs,
                                    _in_ XUSHORT no_of_profiles)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_DeleteTranscode ( xsignup_list_handle,
                                            signup_handle,
                                            transcode_profileIDs,
                                            no_of_profiles);

        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}
/** Get the transcode profiles booked for given signup  **/
XSTATUS LPSSIGNUP_GetTranscodeProfiles (_in_ XSIGNUP_LIST_HANDLE xsignup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle,
                                        _out_ XULONG* transcode_profileIDs,
                                        _out_ XUSHORT* no_of_profiles)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSSIGNUP_LockXSignupDB(xsignup_list_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XSIGNUP_GetTranscodeProfiles ( xsignup_list_handle,
                                                 signup_handle,
                                                 transcode_profileIDs,
                                                 no_of_profiles);

        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    return xstatus;
}
#endif /* FEATURE_SYNC_AND_GO */

#ifdef FEATURE_PPVR_SUPPORT

XSTATUS LPSSIGNUP_GetSignupHandleFromXtvLocator(_in_ LOCATOR *xtv_event_locator, _in_out_ XTV_COLLECTION_TYPE *collection_type, _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS         xstatus         = XSTATUS_ERROR         ;
    XPUSH_CRID      xpush_crid      = {{0}}                 ;
    CRID_INFO       crid_info       = {0}                   ;
    XSIGNUP_LIST_HANDLE     xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;
    XTV_BOOKING_TYPE        booking_type        = XTV_BOOKING_TYPE_UNKNOWN;
    XSIGNUP_HANDLE          xsignup_handle = {0};
    XULONG prog_id = 0;
    DBP_SIGNUP_CONTENT_REQUEST content_request = INITIALIZE_DBP_SIGNUP_CONTENT_REQUEST;
    DP_CONTENT_PROPERTY content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RESULT content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  content_res_props = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    SYSTEM_STATUS   sys_status;
    EMD_SIGNUP_PROP  prop_id_list[1] = {EMD_SIGNUP_PROP_AUTO_ID};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPSSIGNUP_GetSignupHandleFromXtvLocator ", "Entry"));

    if(xtv_event_locator != NULL && (f_signup_db_ready_state == XSIGNUP_READY))
    {
        prog_id = (xtv_event_locator->loc).xtv_prog_id;

        switch(*collection_type)
        {
            case XTV_COLLECTION_TYPE_SERIES:

                xstatus =  LPSDP_GetXTVEventCridInfo(prog_id, &crid_info);

                if(xstatus == XSTATUS_OK && crid_info.series_id != ILLEGAL_SERIES_ID)
                {
                    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();

                    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);

                    /*call createcrid() */
                    CreateCrid(&xpush_crid,crid_info.series_id, XTV_COLLECTION_TYPE_SERIES);
                    xstatus = LPSSIGNUP_FindByCrid (xsignup_list_handle, signup_handle, &xpush_crid);
                }
                break;
            case XTV_COLLECTION_TYPE_XPUSH:
            case XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE:
            case XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE:

                xstatus = LPSDPXCTLGSER_GetXTVEventSignupHandle(prog_id, &xsignup_handle);

                if((xstatus == XSTATUS_OK) && (xsignup_handle.id != XSIGNUP_ILLEGAL_ID))
                {
                    /* setting filter */
                    signup_handle->id = XSIGNUP_ILLEGAL_ID;
                    content_request.filter_str = NULL;
                    content_request.filter_content.num_of_properties = 1U;
                    content_request.filter_content.content_property = &content_property;
                    content_property.pvr_property_id = EMD_SIGNUP_PROP_AUTO_ID;
                    content_property.property_value.integer_value = xsignup_handle.id;

                    content_request.db_type = PVRDB_DB_TYPE_SIGNUP;
                    content_request.num_of_req_results = 1U;
                    content_request.content_req_prop.num_props = 1U;
                    content_request.content_req_prop.prop_id_list = (ULONG *)prop_id_list;
                    content_res_props.integer_value = &(signup_handle->id);
                    content_result.content_res_props = &content_res_props;
                    sys_status = DBP_GetContent(&content_request, &content_result);

                    if( (DP_API_STATUS_OK == sys_status ) &&
                        (XSIGNUP_ILLEGAL_ID != signup_handle->id))
                    {
                        signup_handle->row = xsignup_handle.row;
                    }

                    /* convert status to system status */
                     xstatus = SYSTEM_STATUS_TO_XSTATUS(sys_status);
                }
                break;
            default:
                xstatus = XSTATUS_ERROR;
                break;
        }

        if((xstatus == XSTATUS_OK) && (signup_handle->id != XSIGNUP_ILLEGAL_ID))
        {
            XULONG l_booking_type = 0;
            xstatus = LPSDP_GetXTVEventBookingType(prog_id, &l_booking_type);
            booking_type = (XTV_BOOKING_TYPE)l_booking_type;
        }

        if(xstatus == XSTATUS_OK)
        {
            switch(booking_type)
            {
                case XTV_BOOKING_TYPE_SERIES:
                    *collection_type = XTV_COLLECTION_TYPE_SERIES;
                    break;

                case XTV_BOOKING_TYPE_MANUAL_RECORD:
                    *collection_type = XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE;
                    break;
#ifdef FEATURE_XPUSH
                case XTV_BOOKING_TYPE_XPUSH:
                    *collection_type = XTV_COLLECTION_TYPE_XPUSH;
                    break;
#endif
                default:
                    break;
            }
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSSIGNUP_GetSignupHandleFromXtvLocator",
                    "f_signup_db_ready_state =%d",  f_signup_db_ready_state));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPSSIGNUP_GetSignupHandleFromXtvLocator ", "Exit"));

    return xstatus;
}

#else

XSTATUS LPSSIGNUP_GetSignupHandleFromXtvLocator(_in_ LOCATOR *xtv_event_locator, _in_out_ XTV_COLLECTION_TYPE *collection_type, _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS         xstatus         = XSTATUS_ERROR         ;
    XPROGHANDLE     prog_handle     = XPROGHANDLE_ILLEGAL   ;
    XCATHANDLE      cat_handle      = XCATHANDLE_ILLEGAL    ;
    XPUSH_CRID      xpush_crid      = {{0}}                 ;
    CRID_INFO       crid_info       = {0}                   ;
    XSIGNUP_LIST_HANDLE     xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;
    XTV_BOOKING_TYPE        booking_type        = XTV_BOOKING_TYPE_UNKNOWN;
    XSIGNUP_HANDLE          xsignup_handle = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPSSIGNUP_GetSignupHandleFromXtvLocator ", "Entry"));

    cat_handle  = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    if(xtv_event_locator != NULL && (f_signup_db_ready_state == XSIGNUP_READY))
    {
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(cat_handle, xtv_event_locator, &prog_handle);
        if(prog_handle != XPROGHANDLE_ILLEGAL)
        {
            switch(*collection_type)
            {
                case XTV_COLLECTION_TYPE_SERIES:
                    xstatus = LPSXCTLGSER_GetXTVEventCridInfo(cat_handle, prog_handle, &crid_info);
                    if(xstatus == XSTATUS_OK && crid_info.series_id != ILLEGAL_SERIES_ID)
                    {
                        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
                        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);
                        /*call createcrid() */
                        CreateCrid(&xpush_crid,crid_info.series_id, XTV_COLLECTION_TYPE_SERIES);
                        /*sprintf((char*)xpush_crid.buf, "%s%u",CRID_SERIES_START, crid_info.series_id);*/
                        xstatus = LPSSIGNUP_FindByCrid (xsignup_list_handle, signup_handle, &xpush_crid);
                    }
                    break;
                case XTV_COLLECTION_TYPE_XPUSH:
                case XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE:
                case XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE:
                    xstatus = LPSXCTLGSER_GetXTVEventSignupHandle(cat_handle, prog_handle, &xsignup_handle);

                    if((xstatus == XSTATUS_OK) && (xsignup_handle.id != XSIGNUP_ILLEGAL_ID))
                    {
                        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(*collection_type);
                        xstatus = LPSSIGNUP_FindById(xsignup_list_handle, xsignup_handle.id, signup_handle);
                    }
                    break;
                default:
                    xstatus = XSTATUS_ERROR;
                    break;
            }

            if((xstatus == XSTATUS_OK) && (signup_handle->id != XSIGNUP_ILLEGAL_ID))
            {
                xstatus = LPSXCTLGSER_GetXTVEventBookingType(cat_handle, prog_handle, (XULONG*)(&booking_type));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSIGNUP_GetSignupHandleFromXtvLocator :",
                    " LPSXCTLGSER_GetXTVEventBookingType xstatus=%d", xstatus));
            }

            if(xstatus == XSTATUS_OK)
            {
                switch(booking_type)
                {
                    case XTV_BOOKING_TYPE_SERIES:
                        *collection_type = XTV_COLLECTION_TYPE_SERIES;
                        break;

                    case XTV_BOOKING_TYPE_MANUAL_RECORD:
                        *collection_type = XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE;
                        break;
#ifdef FEATURE_XPUSH
                    case XTV_BOOKING_TYPE_XPUSH:
                        *collection_type = XTV_COLLECTION_TYPE_XPUSH;
                        break;
#endif
                    default:
                        break;
                }
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSSIGNUP_GetSignupHandleFromXtvLocator",
                " prog_handle ==XPROGHANDLE_ILLEGAL"));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSSIGNUP_GetSignupHandleFromXtvLocator",
            " cat_handle=%d, f_signup_db_ready_state =%d",
            cat_handle, f_signup_db_ready_state));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPSSIGNUP_GetSignupHandleFromXtvLocator ", "Exit"));

    return xstatus;
}

#endif /* FEATURE_PPVR_SUPPORT */

/**************************************************************************
                                STATIC FUNCTIONS
 ***************************************************************************/

#ifdef FEATURE_PPVR_SUPPORT
static XSTATUS LPSDP_XSignupCreateSeriesProperties(_in_ LOCATOR *locator, _out_ XTV_SIGNUP_PROP *signup_prop)
{
    XSTATUS                 xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS           dbp_status = DP_API_STATUS_NOT_OK;
    LOCATOR                 service_loc = {0};
    EPG_SERVICE_INFO        serv_info = {{0}};
    #define MAX_XSIGNUP_SERIES_PROPERTIES   5
    DBP_CONTENT_PROPERTY    ppvr_res_content[MAX_XSIGNUP_SERIES_PROPERTIES] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     result;
    GROUP_INFO group_info = {0};

    result.num_of_properties = MAX_XSIGNUP_SERIES_PROPERTIES;
    result.content_property = &ppvr_res_content[0];

    ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_SERIES_ID;

    ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_EVENT_REF;
    ppvr_res_content[1].property_value.priv_value.size = sizeof(DVB_EVENT_REF);
    ppvr_res_content[1].property_value.priv_value.priv_value = &(signup_prop->locator.loc.evt_ref);

    ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_TITLE;
    ppvr_res_content[2].property_value.char_value.length = MAX_SERIES_EVENT_NAME;
    ppvr_res_content[2].property_value.char_value.char_value = signup_prop->collection_name;

    ppvr_res_content[3].pvr_property_id = EMD_PLANNER_PROP_KEEP_FLAG;
    ppvr_res_content[4].pvr_property_id = EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY;

    dbp_status = DBP_GetContentProperties(locator->loc.xtv_prog_id,
                                          &result);

    if(DP_API_STATUS_OK == dbp_status)
    {
        if(ILLEGAL_SERIES_ID != ppvr_res_content[0].property_value.integer_value)
        {
            signup_prop->group_id = ppvr_res_content[0].property_value.integer_value;
            /*In case of Series Engine need to set expiry date 0 and XTV will take correct Expiry date from Core */
            signup_prop->collection_exp_date = 0;

            signup_prop->locator.loc_type = LOCATOR_TYPE_DVB_EVENT;
            service_loc.loc.srv_ref.original_network_id = signup_prop->locator.loc.evt_ref.original_network_id;
            service_loc.loc.srv_ref.transport_stream_id = signup_prop->locator.loc.evt_ref.transport_stream_id;
            service_loc.loc.srv_ref.service_id = signup_prop->locator.loc.evt_ref.service_id;

            group_info.group_id = signup_prop->group_id;
            xstatus = LPSDVBEIM_GetSeriesExtendedInfo(&group_info);

            if(xstatus == OK)
            {
                strcpy(signup_prop->media_url,group_info.media_url);
            }

            /* Update event cache type and index from service information */
            if(OK == LPSSERVICE_GetEPGServiceInfoFromServiceLocator(
                        &service_loc, &serv_info))
            {
                signup_prop->locator.extra_info.cache_info =
                                serv_info.serv_locator.extra_info.cache_info;
            }

            signup_prop->pin_protected = (BOOLEAN)(ppvr_res_content[3].property_value.integer_value);

            /* Get the start and end guard time set for all kind of booking */
            XSETUP_GetStartRecordGuardTime((XDURATION *)&(signup_prop->start_extension));
            XSETUP_GetEndRecordGuardTime((XDURATION *)&(signup_prop->end_extension));

            signup_prop->signup_priority = ppvr_res_content[4].property_value.integer_value;
            if(signup_prop->signup_priority == CLIENT_GetUserExplicitEventBookingPriority())
            {
                signup_prop->signup_priority = (XULONG)CLIENT_GetDefaultRecurringBookingPriority();
            }
            xstatus = XSTATUS_OK;
        }
        else
        {
            /* Invalid Series Id, returning ERROR assuming user trying to do Series Booking for Non-Series Link event */
            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_XSignupCreateSeriesProperties: ",
                     "ILLEGAL_SERIES_ID for xtv_prog_id[%u]", locator->loc.xtv_prog_id));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPSDP_XSignupCreateSeriesProperties",
                 "DBP_GetContentProperties() failed, status[0x%X], xtv_prog_id[%u]",
                 dbp_status, locator->loc.xtv_prog_id));
    }

    return xstatus;
}
#endif /* FEATURE_PPVR_SUPPORT */

static XSTATUS UpdatePrefIdBuffer(_in_ LOCATOR *locator, XSIGNUP_LIST_HANDLE xsignup_list_handle,
    _in_ XULONG pref_type, _out_ XCHAR *pref_id_buffer)
{
    XSIGNUP_HANDLE      signup_handle   = XSIGNUP_ILLEGAL_HANDLE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG series_id = 0;
    XULONG signup_id = 0;

    if (XTV_EVENT_PREF_SERIES == pref_type)
    {
        if (LOCATOR_TYPE_XTV_EVENT == locator->loc_type)
        {
            xstatus = LPS_API_XSignupGetSignupIdFromXtvLocator(locator, &signup_id);

            LPS_API_XSignupGetGroupIdFromSignupId(signup_id, XTV_COLLECTION_TYPE_SERIES, &series_id);
        }
        else if (LOCATOR_TYPE_GROUP_CONTENT == locator->loc_type)
        {
            xstatus = LPS_API_UTIL_GetSeriesIdFromCU(locator->content_identifier, &series_id, sizeof(series_id));
        }
        sprintf((char *)pref_id_buffer, "series_id:///[%d]",(int)series_id);
    }

    else if (XTV_EVENT_PREF_SIGNUP == pref_type)
    {
        if (LOCATOR_TYPE_XTV_EVENT == locator->loc_type)
        {
            xstatus = LPS_API_XSignupGetSignupIdFromXtvLocator(locator, &signup_id);
        }
        else if (LOCATOR_TYPE_GROUP_CONTENT == locator->loc_type)
        {
            xstatus = LPS_API_UTIL_GetSignupIdFromCU(locator->content_identifier, &signup_id, sizeof(signup_id));
        }

        if (XSTATUS_OK == xstatus)
        {
            xstatus = LPSSIGNUP_FindById (xsignup_list_handle, signup_id, &signup_handle);
        }

        if (XSTATUS_OK == xstatus)
        {
            sprintf((char *)pref_id_buffer, "signup_handle:///[%d]//[%d]",(int)signup_handle.id,(int)signup_handle.row);
        }
    }
    return xstatus;
}

static XBOOL MatchCompleteDelimiter(XUCHAR* event_name_string,
                                    XUCHAR* delimiter,
                                    XBOOL is_unicode,
                                    XUSHORT delim_length)
{
    XBOOL match_found = XFALSE;
    XUCHAR page = 0;
    XUCHAR chapter = 0;
    XUSHORT str_index = 0;
    XUSHORT event_name_index =0;
    XUSHORT unicode_char = 0;
    XUSHORT unicode_delim_char = 0;

    while (str_index <= delim_length)
    {
        if (is_unicode)
        {
            page = event_name_string[event_name_index];
            chapter = event_name_string[event_name_index+1];
            unicode_char = MAKE_UNICODE(page, chapter);
            unicode_delim_char = MAKE_UNICODE( (0), (delimiter[str_index]) );

            if (unicode_delim_char == 0)
            {
                match_found = XTRUE;
                break;
            }

            if (unicode_delim_char != unicode_char)
            {
                break;
            }

            str_index++;
            event_name_index +=UNICODE_CHAR_LENGTH;
        }
        else
        {
            if (delimiter[str_index] == '\0')
            {
                match_found = XTRUE;
                break;
            }

            if (delimiter[str_index] != event_name_string[event_name_index])
            {
                break;
            }
            str_index++;
            event_name_index++;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MatchCompleteDelimiter: ",
        "match_found = %d, is_unicode = %d", match_found, is_unicode));
    return match_found;
}

static XUSHORT  GetDelimiterLength(XUCHAR* string_delimiter,
                                   XBOOL is_three_byte_delim,
                                   XBOOL is_unicode)
{
    XUSHORT delim_length = 0;
    if (is_three_byte_delim)
    {
        APIStrLen((XUCHAR*)string_delimiter, &delim_length);
        /* Length of Non standard one byte delimiter(%8C) */
        if (is_unicode)
        {
            delim_length = ((delim_length - 1) * UNICODE_CHAR_LENGTH);
        }
        else
        {
            delim_length = (delim_length - 1);
        }
    }
    else
    {
        /* Length of standard one byte delimiter(0x8C) */
        if (is_unicode)
        {
            delim_length = UNICODE_CHAR_LENGTH;
        }
        else
        {
            delim_length = 1;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetDelimiterLength: ",
        "delimiter length = %d", delim_length));
    return delim_length ;
}

/*to check the delimiter type*/
static XBOOL CheckDelimiterType(XUCHAR* event_name_string,
                                XBOOL is_unicode,
                                XBOOL* is_three_byte_delim)
{
    XUCHAR page = 0;
    XUCHAR chapter = 0;

    XUSHORT unicode_char = 0;
    XUSHORT unicode_delim_char = 0;
    XBOOL series_name_start_found = XFALSE;
    XUSHORT delim_length = 0;

    /* Find the delimeter length for Non standard delimeter (%8C)  */
    delim_length = GetDelimiterLength(f_series_name_start_delimiter, XTRUE, is_unicode);

    if (is_unicode)
    {
        unicode_delim_char = MAKE_UNICODE(0, (f_series_name_start_delimiter[0]) );

        page  = event_name_string[0];
        chapter =  event_name_string[1];
        unicode_char = MAKE_UNICODE( page, chapter);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckDelimiterType : ",
            "unicode_char = %d, unicode_delim_char = %d",
                                                    unicode_char, unicode_delim_char));
        /* For standard way delimiter comparision */
        if (unicode_char == START_OF_UNICODE_SERIES_NAME_CHAR)
        {
             series_name_start_found = XTRUE;
            *is_three_byte_delim = XFALSE;
        }
        else if (unicode_char == unicode_delim_char)    /* For non standard way delimiter comparision */
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckDelimiterType :",
                " calling MatchCompleteDelimiter is_unicode = %d", is_unicode));
            series_name_start_found = MatchCompleteDelimiter
                (event_name_string, f_series_name_start_delimiter, is_unicode, delim_length);
            if (series_name_start_found)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckDelimiterType: ",
                    "series_name_start_found"));
                *is_three_byte_delim = XTRUE;
                series_name_start_found = XTRUE;
            }/*end of if (series_name_start_found)*/
        } /*end of if (*event_name_string == *f_series_name_start_delimiter)*/
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckDelimiterType : ",
            "event_name_string[0] = %d", event_name_string[0]));
        if (event_name_string[0] == START_OF_SERIES_NAME_CHAR)
        {
            series_name_start_found = XTRUE;
            *is_three_byte_delim = XFALSE;
        }
        else if (event_name_string[0] == f_series_name_start_delimiter[0])
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckDelimiterType : ",
                "calling MatchCompleteDelimiter is_unicode = %d", is_unicode));
            series_name_start_found = MatchCompleteDelimiter(event_name_string,
                f_series_name_start_delimiter, is_unicode, delim_length);
            if (series_name_start_found)
            {
                *is_three_byte_delim = XTRUE;
                series_name_start_found = XTRUE;
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckDelimiterType: ",
        "series_name_start_found =%d,  is_unicode = %d,  is_three_byte_delim = %d",
        series_name_start_found, is_unicode, *is_three_byte_delim));
    return series_name_start_found;
}

static XBOOL IsLanguagePrefix(_in_ XUCHAR first_char, _out_ XBOOL* is_unicode,
                              _out_ USHORT* lang_pref_len, _out_  XBOOL *is_utf8)
{
    XBOOL is_language_prefix = XFALSE;
    *lang_pref_len = 0;
    *is_unicode = XFALSE;
    *is_utf8 = XFALSE;

    switch (first_char)
    {
        case DVB_8859_EXT_PRE:
            *lang_pref_len = DVB_8859_EXT_PRE_LANGUAGE_PREFIX_LENGTH;
            is_language_prefix = XTRUE;
            break;

        case DVB_CYRILLIC_PRE:
        case DVB_ARABIC_PRE:
        case DVB_GREEK_PRE:
        case DVB_HEBREW_PRE:
        case DVB_LATIN5_PRE:
        case DVB_LATIN6_PRE:
        case DVB_THAI_PRE:
        case NDS_REVERSED_HEBREW:
            is_language_prefix = XTRUE;
            *lang_pref_len = DEFAULT_LANGUAGE_PREFIX_LENGTH;
            break;

        /*Chinese and Unicode character.*/
        case DVB_UNICODE_PRE:
        case DVB_GB2312_PRE:
            *is_unicode = XTRUE;
            *lang_pref_len = DEFAULT_LANGUAGE_PREFIX_LENGTH;
            is_language_prefix = XTRUE;
            break;

        case DVB_UTF8_PRE:
            *lang_pref_len = DEFAULT_LANGUAGE_PREFIX_LENGTH;
            is_language_prefix = XTRUE;
            *is_utf8 = XTRUE;
            break;

        default:
            break;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " IsLanguagePrefix :",
               "is_language_prefix %d is_unicode %d, lang_pref_len = %d, is_utf8 = %d",
               is_language_prefix, *is_unicode, *lang_pref_len, *is_utf8));
    return is_language_prefix;
}


/*To get the Delimirter character and to get the lengeth of that from the input string */
static ULONG GetUTF8CharAndLength(_in_ XUCHAR* string, _out_ XUSHORT *delim_length)
{
    ULONG delimiter_char = 0;

    if (string[0] < 0xC0)
    {
        *delim_length = 1;
    }
    else if ((string[0] >= 0xC0) && (string[0] < 0xE0))
    {
        *delim_length = 2;
    }
    else if ((string[0] >= 0xE0) && (string[0] < 0xF0))
    {
        *delim_length = 3;
    }
    else
    {
        *delim_length = 4;
    }
    LPS_UTIL_GetUlongFromByteArray(string, *delim_length, &delimiter_char);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " GetUTF8CharAndLength :",
                "delim_length = %d delimiter_char: [%x]", *delim_length, delimiter_char));
    return delimiter_char;
}

/* Method to get the UTF8 equavalent delimiter values and the length of
   the UTF8 delimiter returned, based on the input string */
static ULONG GetUTF8CharsAndLength(_in_ XUCHAR* string,
                    _in_ USHORT num_of_bytes, _out_ XUSHORT *delim_length)
{
    ULONG delimiter_char = 0;
    USHORT i = 0;

    *delim_length = 0;

    for (i = 0; i < num_of_bytes; i++)
    {
        if (string[i] == '\0')
        {
            break;
        }

        if (string[i] < 0xC0)
        {
            *delim_length += 1;
        }
        else if ((string[i] >= 0xC0) && (string[i] < 0xE0))
        {
            *delim_length += 2;
        }
        else if ((string[i] >= 0xE0) && (string[i] < 0xF0))
        {
            *delim_length += 3;
        }
        else
        {
            *delim_length += 4;
        }
    }
        LPS_UTIL_GetUlongFromByteArray(string, *delim_length, &delimiter_char);

    return delimiter_char;
}

static void ConvertDelimiterToUTF8(_in_ ULONG input_delimiter, _out_ ULONG *out_delimiter)
{
    ULONG len = 0;
    UBYTE byte_len = 0;
    BOOLEAN append = FALSE;
    XUCHAR delim_buff[MAX_DELIMITER_SIZE + 1] = {0};
    ULONG temp_delimiter = 0;
    STATUS status = ERROR;

    append = LPS_UTIL_ConvertUlongToByteArray(input_delimiter, (MAX_DELIMITER_SIZE + 1),
                                                                    delim_buff, &byte_len);

    if (append == TRUE)
    {
        status = LPS_UTIL_ConvertDelimiterToUTF8(MAX_DELIMITER_SIZE, byte_len, &len,
                                                                            delim_buff);

        if (status == OK)
        {
            LPS_UTIL_GetUlongFromByteArray(delim_buff, len,&temp_delimiter);
            *out_delimiter = temp_delimiter;
        }
    }
}

static XSTATUS ExtractSignupGroupNameFromUTF8(_in_ XUCHAR *event_name_string,
                                      _in_out_ XUSHORT event_name_index, _out_ XUCHAR *group_name,
									  _out_ BOOLEAN  * is_group_name_signaled  )
{
    XUSHORT char_length = 0;
    XUSHORT c_length = 0;
    XUSHORT str_index = 0;
    ULONG utf_char = 0;

    /* group_name_delimiter_found will be updated for the projects which require
       group name delimiters. Initialised with TRUE as in case of ASTRO even if
       the group name delimiter is not present parsing should be done */
    BOOLEAN group_name_delimiter_found = TRUE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ExtractSignupGroupNameFromUTF8 :", " "));

    /* Skip the Group Name delimiter if provided by client. */
    //TODO: handle the non project specific delimiters.
    if (f_utf8_delimiters.group_name)
    {
        group_name_delimiter_found = SkipGroupNameDelimiter(event_name_string,
                                               f_utf8_delimiters.group_name,
                                               &event_name_index);
    }

    /* Iterate through the input string. */
    if (group_name_delimiter_found)
    {
        while ((event_name_index < MAX_SERIES_EVENT_NAME) &&
                  (event_name_string[event_name_index] != '\0'))
        {
            /* Append the character to the output buffer untill chapter_name or episode_name
            delimiter or null terminator found. */
            utf_char = GetUTF8CharAndLength((event_name_string + event_name_index),
                &char_length);
            if (0 == strncmp((char *)f_series_name_start_delimiter, (char *)event_name_string, strlen((char *)f_series_name_start_delimiter)))
            {
                utf_char = GetUTF8CharsAndLength((event_name_string + event_name_index),
                                            strlen((char *)f_series_name_start_delimiter), &c_length);
            }


            if ((utf_char == f_utf8_delimiters.chapter_number) ||
                 (utf_char ==  f_utf8_delimiters.episode_name))
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ExtractSignupGroupNameFromUTF8 :",
                            "chapter number start delimiter"
                            " or event name start delimiter encountered"));
                break;
            }

            CopyUTF8Char(&event_name_string[event_name_index], char_length,
                            &group_name[str_index], &str_index, &event_name_index);
        }
        group_name[str_index] = '\0';
    }
    else
    {
        memcpy(group_name, &event_name_string[event_name_index],
            (MAX_SERIES_EVENT_NAME - event_name_index));
    }

    if(is_group_name_signaled != NULL)
    {
        *is_group_name_signaled = group_name_delimiter_found;
    }

    return XSTATUS_OK;
}

static XSTATUS ExtractSignupChapterNumberFromUTF8(_in_ XUCHAR *event_name_string,
                                      _in_out_ XUSHORT event_name_index, _out_ XUCHAR *chapter_number)
{
    XUSHORT char_length = 0;
    XUSHORT str_index = 0;
    ULONG utf_char = 0;
    /* group_name_delimiter_found will be updated for the projects which require
      group name delimiters. Initialised with TRUE as in case of ASTRO even if
       the group name delimiter is not present parsing should be done */
    BOOLEAN group_name_delimiter_found = TRUE;
    BOOLEAN chapter_number_delimiter_found = FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ExtractSignupChapterNumberFromUTF8 :", " "));

    if (f_utf8_delimiters.chapter_number == 0)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ExtractSignupChapterNumberFromUTF8",
                                                       " Chapter name start delimiter not defined by project"));
        return xstatus;
    }

    /* Skip the Group Name delimiter if provided by client. */
    //TODO: handle the non project specific delimiters.
    if (f_utf8_delimiters.group_name)
    {
        group_name_delimiter_found = SkipGroupNameDelimiter(event_name_string,
                                               f_utf8_delimiters.group_name,
                                               &event_name_index);
    }

    if (group_name_delimiter_found)
    {
        /* Move untill chapter number start delimiter found */
        chapter_number_delimiter_found = CheckAndMoveUntilDelimiterFound(event_name_string,
                                                          f_utf8_delimiters.chapter_number, &event_name_index);

        /* If the chap chapter_number_delimiter is present only then proceed for
           the parsing, else return the input string itself as the chapter number */
        if (chapter_number_delimiter_found == TRUE)
        {
            /* If the episode_name_delimiter is present then, return the string
               untill episode_name_delimiter is encountered, else return the string
               after the chapter_number_start_delimiter untill the end of string */
            if (f_utf8_delimiters.episode_name != 0)
            {
                while ((event_name_index < MAX_SERIES_EVENT_NAME) &&
                            (event_name_string[event_name_index] != '\0'))
                {
                    utf_char = GetUTF8CharAndLength((event_name_string + event_name_index),
                                                    &char_length);

                    if (utf_char == f_utf8_delimiters.episode_name)
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ExtractSignupChapterNumberFromUTF8 :",
                                                     "episode name start delimiter encountered"));
                        break;
                    }
                    CopyUTF8Char(&event_name_string[event_name_index], char_length,
                                                        &chapter_number[str_index],
                                                        &str_index,
                                                        &event_name_index);
                }
                chapter_number[str_index] = '\0';
            }
            else
            {
                memcpy(chapter_number, &event_name_string[event_name_index],
                    (MAX_SERIES_EVENT_NAME - event_name_index));
            }
            xstatus = XSTATUS_OK;
        }
    }

    if ((group_name_delimiter_found == FALSE) || (chapter_number_delimiter_found == FALSE))
    {
        xstatus = XSTATUS_ERROR;
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ExtractSignupChapterNumberFromUTF8",
                                                       " chapter_number_delimiter not found"));
    }

    return xstatus;
}

static XSTATUS ExtractSignupEpisodeNameFromUTF8(_in_ XUCHAR *event_name_string,
                                      _in_out_ XUSHORT event_name_index, _out_ XUCHAR *episode_name)
{
    /* group_name_delimiter_found will be updated for the projects which require
       group name delimiters. Initialised with TRUE as in case of ASTRO even if
       the group name delimiter is not present parsing should be done */
    BOOLEAN group_name_delimiter_found = TRUE;
    BOOLEAN episode_name_delimiter_found = FALSE;
    XUSHORT indx = event_name_index;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ExtractSignupEpisodeNameFromUTF8 :"," "));

    /* Parse only if project has defined the episode_name_start_delimiter, else
       return the input string itself as the episode name */
    if (f_utf8_delimiters.episode_name != 0)
    {
        /* Skip the Group Name delimiter if provided by client. */
        //TODO: handle the non project specific delimiters.
        if (f_utf8_delimiters.group_name)
        {
            group_name_delimiter_found = SkipGroupNameDelimiter(event_name_string,
                                                       f_utf8_delimiters.group_name,
                                                   &indx);
        }

        if (group_name_delimiter_found)
        {
            episode_name_delimiter_found =
            CheckAndMoveUntilDelimiterFound(event_name_string,
                                            f_utf8_delimiters.episode_name,
                                            &indx);

            /* If the episode name delimiter is found then return the string
               after the episode name delimiter untill the end of string */
            if (episode_name_delimiter_found == TRUE)
            {
                memcpy(episode_name, &event_name_string[indx],
                    (MAX_SERIES_EVENT_NAME - indx));
                xstatus = XSTATUS_OK;
            }
        }
    }

    if (group_name_delimiter_found == FALSE)
    {
        memcpy(episode_name, &event_name_string[event_name_index],
            (MAX_SERIES_EVENT_NAME - event_name_index));
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}

static BOOLEAN SkipGroupNameDelimiter(_in_ XUCHAR *event_name_string,
        _in_ ULONG group_name_delimiter, _in_out_ XUSHORT *event_name_index)
{
    XUSHORT delim_length = 0;
    BOOLEAN delimiter_found = FALSE;
    ULONG utf_char = 0;
    if (0 == strncmp((char *)f_series_name_start_delimiter, (char *)event_name_string, strlen((char *)f_series_name_start_delimiter)))
    {
        utf_char = GetUTF8CharsAndLength(&event_name_string[*event_name_index],
                            strlen((char *)f_series_name_start_delimiter), &delim_length);
    }
    else
    {
        utf_char = GetUTF8CharAndLength(&event_name_string[*event_name_index], &delim_length);
    }

    /* Check and skip the group name start delimiter */
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " SkipGroupNameDelimiter :",
                                 "utf_char: [0x%x]", utf_char));

    if (group_name_delimiter == utf_char)
    {
        *event_name_index += delim_length;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " SkipGroupNameDelimiter :",
                                     "group name start delimiter present"));
        delimiter_found = TRUE;
    }

    return delimiter_found;
}

static BOOLEAN CheckAndMoveUntilDelimiterFound(_in_ XUCHAR *event_name_string,
        _in_ ULONG delimiter, _out_ XUSHORT *event_name_index)
{
    XUSHORT delim_length = 0;
    ULONG utf8_char = 0;
    BOOLEAN found = FALSE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " CheckAndMoveUntilDelimiterFound :", ""));

    while ((*event_name_index < MAX_SERIES_EVENT_NAME) &&
        (event_name_string[*event_name_index] != '\0'))
    {
        utf8_char = GetUTF8CharAndLength((event_name_string + *event_name_index),
                        &delim_length);

        *event_name_index += delim_length;

        if (utf8_char == delimiter)
        {
            found = TRUE;
            break;
        }
    }

    return found;
}

static void CopyUTF8Char(_in_ XUCHAR *input_string,
                         _in_  XUSHORT  length,
                         _out_ XUCHAR  *output_string,
                         _out_ XUSHORT *str_index,
                         _out_ XUSHORT *event_name_index)
{
    /* Copy each character */
    memcpy(output_string, input_string, length);

    *str_index += length;
    *event_name_index += length;
}

/* To extract series/group name.*/
static XSTATUS ExtractSignupGroupName(XUCHAR *event_name_string,
                                      XUSHORT event_name_index,
                                      XUCHAR *series_name,
                                      XBOOL is_unicode,
                                      XBOOL copy_default_group_name)
{

    XBOOL series_name_start_found = XFALSE;
    XBOOL is_three_byte_delim = XFALSE;
    XUSHORT delim_length = 0;
    XUCHAR page = 0;
    XUCHAR chapter = 0;
    XUSHORT unicode_char = 0;
    XUSHORT str_index = 0;

    series_name_start_found = CheckDelimiterType (&event_name_string[event_name_index], is_unicode, &is_three_byte_delim);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupGroupName : ",
        "series_name_start_found = %d", series_name_start_found));
    if (series_name_start_found)
    {
        /*skip the delimiter.*/
        delim_length = GetDelimiterLength(f_series_name_start_delimiter, is_three_byte_delim, is_unicode);
        event_name_index += delim_length;
    }

    while (event_name_index < MAX_SERIES_EVENT_NAME)
    {
        /* Terminate when the null terminator is encountred */
        if (is_unicode)
        {
            page = event_name_string[event_name_index];
            chapter = event_name_string[event_name_index+1];
            unicode_char = MAKE_UNICODE( page, chapter);

            if (unicode_char == 0)
            {
                series_name[str_index] = 0;
                series_name [str_index+1] = 0;
                break;
            }
        }
        else
        {
            if (event_name_string[event_name_index] == '\0')
            {
                series_name[str_index] = '\0';
                break;
            }
        }

        if (series_name_start_found)
        {
            /*check for event name start delim or chapter number start delim. if found break the loop */
            if (is_three_byte_delim)
            {
                delim_length = GetDelimiterLength(f_chapter_num_start_delimiter, XTRUE,is_unicode);
                if (MatchCompleteDelimiter(&event_name_string[event_name_index], f_chapter_num_start_delimiter, is_unicode, delim_length)
                    || MatchCompleteDelimiter(&event_name_string[event_name_index], f_event_name_start_delimiter, is_unicode, delim_length))
                {
                    if (is_unicode)
                    {
                        series_name[str_index] = 0;
                        series_name[str_index+1] = 0;
                    }
                    else
                    {
                        series_name[str_index] = '\0';
                    } /*End of if (is_unicode) */

                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupGroupName : ",
                        "event name start or chapter number start found"));
                    break;
                } /*end of if (MatchCompleteDelimiter()*/
            } /*end of if (is_three_byte_delim)*/
            else
            {
                if (is_unicode)
                {
                    if (unicode_char == START_OF_UNICODE_EPISODE_NAME_CHAR ||
                        unicode_char == START_OF_UNICODE_CHAPTER_NUMBER_CHAR)
                    {
                        series_name[str_index] = 0;
                        series_name[str_index+1] = 0;
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupGroupName : ",
                            "event name start or chapter number start found"));
                        break;
                    }
                }/*end of if (is_unocode)*/
                else
                {
                    if (event_name_string[event_name_index] == START_OF_EPISODE_NAME_CHAR ||
                        event_name_string[event_name_index] == START_OF_CHAPTER_NUMBER_CHAR)
                    {
                        series_name[str_index] = '\0';
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupGroupName : ",
                            "event name start or chapter number start found"));
                        break;
                    }
                }
            }/*end of else*/
        } /*end of if (series_name_start_found)*/

        /* Copy each character */
        if (is_unicode)
        {
            if ((XTRUE == series_name_start_found) || (XTRUE == copy_default_group_name))
            {
                series_name[str_index] = event_name_string[event_name_index];
                series_name[str_index + 1] = event_name_string[event_name_index + 1];
                str_index += UNICODE_CHAR_LENGTH;
            }
            event_name_index +=UNICODE_CHAR_LENGTH;
        }
        else
        {
            if ((XTRUE == series_name_start_found) || (XTRUE == copy_default_group_name))
            {
                series_name[str_index] = event_name_string[event_name_index];
                str_index++;
            }
            event_name_index++;
        }

    }/*end of while*/

    return XSTATUS_OK;
}

static XSTATUS ExtractSignupEventChapterNumber(XUCHAR *event_name_string,
                                               XUSHORT event_name_index,
                                               XUCHAR *chapter_num,
                                               XBOOL is_unicode)
{
    XUCHAR page = 0;
    XUCHAR chapter = 0;
    XUSHORT unicode_char = 0;
    XBOOL chapter_num_start_found = XFALSE;
    XBOOL is_three_byte_delim = XFALSE;
    XBOOL series_name_start_found = XFALSE;
    XUSHORT delim_length = 0;
    XUSHORT str_index = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    /*from the first character check for the delimiter type.*/
    series_name_start_found = CheckDelimiterType (&event_name_string[event_name_index], is_unicode, &is_three_byte_delim);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventChapterNumber : ",
        "series_name_start_found = %d", series_name_start_found));
    if (series_name_start_found)
    {
        /*skip the delimiter.*/
        delim_length = GetDelimiterLength(f_series_name_start_delimiter, is_three_byte_delim, is_unicode);
        event_name_index += delim_length;
    }

    /*loop untill end of string not found*/
    while (event_name_index < MAX_SERIES_EVENT_NAME)
    {
        /* Terminate when the null terminator is encountred */
        if (is_unicode)
        {
            /*get the unicode character.*/
            page = event_name_string[event_name_index];
            chapter = event_name_string[event_name_index+1];
            unicode_char = MAKE_UNICODE( page, chapter);

            if (unicode_char == 0)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventChapterNumber : ",
                    "End of string found. break the loop."));
                chapter_num[str_index] = 0;
                chapter_num [str_index+1] = 0;
                break;
            }
        }
        else
        {
            if (event_name_string[event_name_index] == '\0')
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventChapterNumber : ",
                    "End of string found. break the loop."));
                chapter_num[str_index] = '\0';
                break;
            }
        }

        /* if series_name_start_found then only check for other delimiters,
            else copy whole string */
        if (series_name_start_found)
        {
            if (!chapter_num_start_found)
            {
                /*check if chapter num start delimiter present.*/
                if (is_three_byte_delim)
                {
                    delim_length = GetDelimiterLength(f_chapter_num_start_delimiter, XTRUE, is_unicode);
                    if (MatchCompleteDelimiter(&event_name_string[event_name_index], f_chapter_num_start_delimiter, is_unicode, delim_length))
                    {
                        chapter_num_start_found = XTRUE;
                    } /*end of if (MatchCompleteDelimiter()*/
                }

                else
                {
                    if (is_unicode)
                    {
                        if (unicode_char == START_OF_UNICODE_CHAPTER_NUMBER_CHAR )
                        {
                            chapter_num_start_found = XTRUE;
                        }
                    }
                    else
                    {
                        if (event_name_string[event_name_index] == START_OF_CHAPTER_NUMBER_CHAR )
                        {
                            chapter_num_start_found = XTRUE;
                        }
                    }
                }

                if (chapter_num_start_found)
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventChapterNumber : ",
                        "chapter_num_start_found = %d", chapter_num_start_found));
                    delim_length = GetDelimiterLength(f_chapter_num_start_delimiter, is_three_byte_delim, is_unicode);
                    event_name_index = event_name_index + delim_length;
                }
            }/*end of if (!chapter_num_start_found) */
            else
            {
                if (is_three_byte_delim)
                {
                    /*extract the chapter Number string up to event name.*/
                    delim_length = GetDelimiterLength(f_event_name_start_delimiter, XTRUE, is_unicode);
                    if (MatchCompleteDelimiter(&event_name_string[event_name_index], f_event_name_start_delimiter, is_unicode, delim_length))
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventChapterNumber : ",
                            "event name start delimiter found "));

                        if (is_unicode)
                        {
                            chapter_num[str_index] = 0;
                            chapter_num [str_index+1] = 0;
                        }
                        else
                        {
                            chapter_num[str_index] = '\0';
                        }
                        break;
                    } /*end of if (MatchCompleteDelimiter()*/
                }
                else
                {
                    if (is_unicode)
                    {
                        if (unicode_char == START_OF_UNICODE_EPISODE_NAME_CHAR )
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventChapterNumber : ",
                                "event name start delimiter found "));
                            chapter_num[str_index] = 0;
                            chapter_num [str_index+1] = 0;
                            break;
                        }
                    }
                    else
                    {
                        if (event_name_string[event_name_index] == START_OF_EPISODE_NAME_CHAR )
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventChapterNumber : ",
                                "event name start delimiter found "));
                            chapter_num[str_index] = '\0';
                            break;
                        }
                    }
                }
            }/*end of if (chapter_num_start_found)*/
        }

        /* copy each character only if chapter num start delimiter found */
        if (is_unicode)
        {
            if ( chapter_num_start_found == XTRUE )
            {
                chapter_num[str_index] = event_name_string[event_name_index];
                chapter_num[str_index+1] = event_name_string[event_name_index+1];
                str_index += UNICODE_CHAR_LENGTH;
            }
            event_name_index += UNICODE_CHAR_LENGTH;
        }
        else
        {
            if ( chapter_num_start_found == XTRUE )
            {
                chapter_num[str_index] = event_name_string[event_name_index];
                str_index++;
            }
            event_name_index++;
        }
    } /*end of while*/

    /* If chapter number is not found then return ERROR */
    if (chapter_num_start_found)
    {
        xstatus = XSTATUS_OK;
    }
    return xstatus;
}

static XBOOL GetSeriesNameStartDelimiter(_in_ XUCHAR *event_name_string,
                                         _in_ XBOOL is_unicode,
                                         _out_ SERIES_DELIMITERS *delimiters,
                                         _out_ XBOOL *is_client_provided_delimiters,
                                         _out_ XUSHORT *delim_length,
                                         _in_out_ XUSHORT *event_name_index,
                                         _out_ XBOOL *is_three_byte_delim)
{
    XBOOL series_name_start_found = XFALSE;
    XBOOL series_name_delimiter_defined = XFALSE;
    STATUS status = ERROR;
    UBYTE series_name_delimiter_length = 0;
    XUCHAR series_name_delimiter_array[MAX_DELIMITER_SIZE + 1] = {0,};

    /* Check whether client has provided the delimiters or not. If yes
       use the client defined delimiters else follow the existing mechanism. */
    status = CLIENT_GetSeriesDelimeter(delimiters);

    if (status == OK)
    {
        *is_client_provided_delimiters = XTRUE;

        /* Check whether series name start delimiter is provided or not. */
        series_name_delimiter_defined  =
            LPS_UTIL_ConvertUlongToByteArray(delimiters->group_name,
                MAX_DELIMITER_SIZE, series_name_delimiter_array, &series_name_delimiter_length);

        /* If provided, calculate the length and skip the same. */
        if (series_name_delimiter_defined)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSeriesNameStartDelimiter : ",
                "series_name_start_delimiter defined by project"));

            /* Compare and skip the delimiter if present in the input string,
               else continue. */
            if (MatchCompleteDelimiter(&(event_name_string[*event_name_index]),
                        series_name_delimiter_array, is_unicode, series_name_delimiter_length))
            {
                /* Match found. Hence skip the delimiter. */
                if (is_unicode)
                {
                    *event_name_index += (series_name_delimiter_length * UNICODE_CHAR_LENGTH);
                }
                else
                {
                    *event_name_index += series_name_delimiter_length;
                }
                series_name_start_found = XTRUE;
            }
            else
            {
                /* Not matched and hence this string cannot be parsed at all. */
            }
        }
    }
    else
    {
        series_name_start_found = CheckDelimiterType (&event_name_string[*event_name_index],
                                    is_unicode, is_three_byte_delim);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSeriesNameStartDelimiter : ",
            "series_name_start_found = %d", series_name_start_found));

        /* Skip the delimiter, if found. */
        if (series_name_start_found)
        {
            *delim_length = GetDelimiterLength(f_series_name_start_delimiter, *is_three_byte_delim, is_unicode);
            *event_name_index += *delim_length;
        }
    }

    return series_name_start_found;
}

static XSTATUS ExtractSignupEventName(XUCHAR *event_name_string,
                                      XUSHORT event_name_index,
                                      XUCHAR *event_name,
                                      XBOOL is_unicode)
{
    XUCHAR page = 0;
    XUCHAR chapter = 0;
    XUSHORT unicode_char = 0;
    XBOOL event_name_start_found = XFALSE;
    XBOOL series_name_start_found = XFALSE;
    XBOOL is_three_byte_delim = XFALSE;
    XUSHORT str_index = 0;
    XUSHORT delim_length = 0;
    SERIES_DELIMITERS delimiters = {0};
    XBOOL is_client_provided_delimiters = XFALSE;
    UBYTE episode_name_delimiter_length = 0;
    XUCHAR episode_name_delimiter_array[MAX_DELIMITER_SIZE + 1] = {0,};
    XUSHORT indx = event_name_index;

    series_name_start_found = GetSeriesNameStartDelimiter(event_name_string,
                                                    is_unicode,
                                                    &delimiters,
                                                    &is_client_provided_delimiters,
                                                    &delim_length,
                                                    &indx,
                                                    &is_three_byte_delim);

    /* If the project has defined series_name_start_delimiter but the same is
     not present in the input string then, no parsing should be done andthe
     input string itself should be returned as the event name */
    if ((is_client_provided_delimiters == XTRUE) && (delimiters.group_name) &&
        (series_name_start_found == XFALSE))
    {
        memcpy(event_name, &event_name_string[indx],
            (MAX_SERIES_EVENT_NAME - indx));
    }
    else
    {
        if ((is_client_provided_delimiters == XTRUE) && (delimiters.episode_name))
        {
            /* Put the episode_name_delimiter into array and determine the delimiter length */
            LPS_UTIL_ConvertUlongToByteArray(delimiters.episode_name,
                 MAX_DELIMITER_SIZE, episode_name_delimiter_array,
                &episode_name_delimiter_length);
        }

        while (indx < MAX_SERIES_EVENT_NAME)
        {
            /* Terminate when the null terminator is encountred */
            if (is_unicode)
            {
                page = event_name_string[indx];
                chapter = event_name_string[indx+1];
                unicode_char = MAKE_UNICODE( page, chapter);

                if (unicode_char == 0)
                {
                    event_name[str_index] = 0;
                    event_name [str_index+1] = 0;
                    break;
                }
            }
            else
            {
                if (event_name_string[indx] == '\0')
                {
                    event_name[str_index] = '\0';
                    break;
                }
            }

            /* If series_name_start_found or if client defined delimiters, only then
                check for other delimiters, else copy whole string*/
            if ((series_name_start_found == XTRUE) || (is_client_provided_delimiters == XTRUE))
            {
                if (!event_name_start_found)
                {
                    /* If project defined delimiters, compare those values directly. */
                    if (is_client_provided_delimiters)
                    {
                        if (MatchCompleteDelimiter(&(event_name_string[indx]),
                            episode_name_delimiter_array, is_unicode, episode_name_delimiter_length))
                        {
                            if (is_unicode)
                            {
                                indx += (episode_name_delimiter_length * UNICODE_CHAR_LENGTH);
                            }
                            else
                            {
                                indx += episode_name_delimiter_length;
                            }
                            event_name_start_found = XTRUE;

                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventName : ",
                                "series_name_start_found = %d", series_name_start_found));
                        }
                    }
                    else
                    {
                        if (is_three_byte_delim)
                        {
                            delim_length = GetDelimiterLength(f_event_name_start_delimiter, XTRUE, is_unicode);
                            if (MatchCompleteDelimiter(&(event_name_string[indx]), f_event_name_start_delimiter, is_unicode, delim_length))
                            {
                                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventName : ",
                                    "event_name_start_found "));
                                event_name_start_found = XTRUE;
                            }
                        }
                        else
                        {
                            if (is_unicode)
                            {
                                if (unicode_char == START_OF_UNICODE_EPISODE_NAME_CHAR )
                                {
                                    event_name_start_found = XTRUE;
                                }
                            }
                            else
                            {
                                if (event_name_string[indx] == START_OF_EPISODE_NAME_CHAR )
                                {
                                    event_name_start_found = XTRUE;
                                }
                            }
                        }

                        if (event_name_start_found)
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractSignupEventName : ",
                                " event_name_start_found = %d", event_name_start_found));
                            delim_length = GetDelimiterLength(f_event_name_start_delimiter, is_three_byte_delim, is_unicode);
                            indx = indx + delim_length;
                        }
                    }
                }
            }/*end of if ((series_name_start_found == TRUE) || (is_client_provided_delimiters == TRUE)) */

            /* Copy each character if series name start delimiter not found or
           both series name start delimiter and event name start delimiter found */
            if (is_client_provided_delimiters == XTRUE)
            {
                if (event_name_start_found == XTRUE)
                {
                    event_name[str_index] = event_name_string[indx];
                    str_index++;
                }
                indx++;
            }
            else if (is_unicode)
            {
                if (( series_name_start_found == XTRUE && event_name_start_found == XTRUE) ||
                    (series_name_start_found == XFALSE))
                {
                    event_name[str_index] = event_name_string[indx];
                    event_name[str_index + 1] = event_name_string[indx + 1];
                    str_index += UNICODE_CHAR_LENGTH;
                }
                indx += UNICODE_CHAR_LENGTH;
            }
            else
            {
                if ((series_name_start_found == XTRUE && event_name_start_found == XTRUE) ||
                    (series_name_start_found == XFALSE))
                {
                    event_name[str_index] = event_name_string[indx];
                    str_index++;
                }
                indx++;
            }
        }/*end of while*/
    }

    if ((is_client_provided_delimiters == XTRUE) && (series_name_start_found == XFALSE) &&
        (event_name_start_found == XFALSE))
    {
        memcpy(event_name, &event_name_string[event_name_index],
            (MAX_SERIES_EVENT_NAME - event_name_index));
    }
    return XSTATUS_OK;
}

static XSTATUS OpenSignupHandle()
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(f_signup_db_ready_state == XSIGNUP_READY_ACTION_PENDING)
    {
        xstatus = LPSSIGNUP_Open((XSTRING)SIGNUP_LIST_HANDLE_NAME, &f_prioritizer_xsignup_list_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OpenSignupHandle :",
            " LPSSIGNUP_Open xstatus=%d",xstatus));
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus  =  LPSSIGNUP_FilterSortType(f_prioritizer_xsignup_list_handle, XSIGNUP_FILTER_PRIORITIZER, XSIGNUP_SORT_NAME);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OpenSignupHandle :",
            " LPSSIGNUP_FilterSortType xstatus=%d",xstatus));
        /*xstatus |= XSIGNUP_SetResolveFilterFunc(SeriesFilterFunc);*/
        xstatus |= XSIGNUP_SetBestEventFunc(BestEventFilterFunc);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OpenSignupHandle :",
            " XSIGNUP_SetBestEventFunc xstatus=%d",xstatus));

#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
        /* Open another list handle for XPUSH */
        xstatus |= LPSSIGNUP_Open ((XSTRING) SIGNUP_LIST_PUSH_HANDLE_NAME, &f_non_exp_xsignup_list_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OpenSignupHandle :",
            " LPSSIGNUP_Open xstatus=%d",xstatus));
        xstatus |= LPSSIGNUP_FilterSortType(f_non_exp_xsignup_list_handle, XSIGNUP_FILTER_PUSH, XSIGNUP_SORT_NAME);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OpenSignupHandle :",
            " LPSSIGNUP_FilterSortType xstatus=%d",xstatus));
        #endif
        f_signup_db_ready_state = XSIGNUP_READY;

    }
    else if (f_signup_db_ready_state == XSIGNUP_READY)
    {
        /* ULive01917098 - [PPM] XTV initialization failure in case of Opening
         * 'SignUp list context' done from AppEngine task.
         * So returned status 'OK' if it is already opened sucessfully.
         */

        xstatus = XSTATUS_OK;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OpenSignupHandle : ",
            "already done"));
    }

    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OpenSignupHandle :",
            "xstatus=%d",xstatus));
    }

    return xstatus;
}


#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
BOOLEAN IsInteractiveXpushService(LOCATOR* event_locator)
{
    STATUS              status                  = ERROR;
    BOOLEAN             ret_value               = FALSE;
    LOCATOR             push_srv_locator        = {0};
    EPG_SERVICE_INFO    service_info            = {{0}};

    push_srv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    push_srv_locator.loc.srv_ref.service_id = event_locator->loc.evt_ref.service_id;
    push_srv_locator.loc.srv_ref.transport_stream_id = event_locator->loc.evt_ref.transport_stream_id;
    push_srv_locator.loc.srv_ref.original_network_id = event_locator->loc.evt_ref.original_network_id;

    status = LPSSERVICE_GetEPGServiceInfoFromServiceLocator(&push_srv_locator, &service_info);
    if (OK == status)
    {
        if (SRVC_TYPE_RECORDABLE_INTERACTIVE == service_info.serv_type)
        {
            ret_value = TRUE;
        }
    }
    return ret_value;
}
#endif /* FEATURE_XPUSH */

#ifndef FEATURE_PPVR_SUPPORT
/* This function  filters the signup list handle (recurrence/series/push) according to sort type       */
/* while creating the collection info list.Sort type can be based on signup name/priority/booking time */
static XSTATUS FilterSignupListHandleBySortType(_in_ XSIGNUP_LIST_HANDLE  xsignup_list_handle,
                            _in_ XSIGNUP_SORT_FUNC_TYPE sort_type,_in_ XTV_COLLECTION_TYPE collection_type)
{
    XSTATUS xstatus = XSTATUS_OK;
    /*The last signup list handle sort types are maintained to avoid the re-sorting of signup list if
     they are already sorted according to required sort type. This is done to improve the performance. */
    static XSIGNUP_SORT_FUNC_TYPE  last_prioritizer_xsignup_list_handle_sorttype = XSIGNUP_SORT_NAME;
#ifdef FEATURE_XPUSH
    static XSIGNUP_SORT_FUNC_TYPE  last_non_exp_xsignup_list_handle_sorttype = XSIGNUP_SORT_NAME;
#endif

    if (xsignup_list_handle != 0)
    {
        if(( collection_type == XTV_COLLECTION_TYPE_SERIES) ||
            (collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE) ||
            (collection_type == XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE))
        {
            if(last_prioritizer_xsignup_list_handle_sorttype != sort_type)
            {
                xstatus  =  LPSSIGNUP_FilterSortType(xsignup_list_handle, XSIGNUP_FILTER_PRIORITIZER, sort_type);
                if (xstatus == XSTATUS_OK)
                {
                    last_prioritizer_xsignup_list_handle_sorttype = sort_type;
                }
            }
        }
#ifdef FEATURE_XPUSH
        else if(collection_type == XTV_COLLECTION_TYPE_XPUSH)
        {
            if(last_non_exp_xsignup_list_handle_sorttype != sort_type)
            {
                xstatus  =  LPSSIGNUP_FilterSortType(xsignup_list_handle, XSIGNUP_FILTER_PUSH, sort_type);
                if (xstatus == XSTATUS_OK)
                {
                    last_non_exp_xsignup_list_handle_sorttype = sort_type;
                }
            }
        }
#endif
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FilterSignupListHandleBySortType :",
        "xstatus=%d",xstatus));

    return xstatus;
}

static STATUS GetXsignupSortTypeFromAppSignupSortType(_in_ XTV_COLLECTION_SORT_TYPE sort_type,
             _out_ XSIGNUP_SORT_FUNC_TYPE *xsort_type)
{
    STATUS status = OK;

    switch(sort_type)
    {
        case XTV_COLLECTION_SORT_TYPE_PRIORITY:
            *xsort_type = XSIGNUP_SORT_PRIORITY;
            break;

        case XTV_COLLECTION_SORT_TYPE_NAME:
            *xsort_type = XSIGNUP_SORT_NAME;
            break;

        case XTV_COLLECTION_SORT_TYPE_BOOKING_TIME :
            *xsort_type = XSIGNUP_SORT_BOOKING_TIME;
            break;

        case XTV_COLLECTION_SORT_TYPE_BOOKING_TIME_REVERSE:    /*Sort the booking time reverse(Decending Order of time: Recently booked Series@Top) */
            *xsort_type = XSIGNUP_SORT_BOOKING_TIME_REVERSE;
            break;

        default:
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetXsignupSortTypeFromAppSignupSortType :",
            "Unknown Type XTV Collection Sort Type = %ul\n",sort_type));
        break;
    }
    return status;
}
#endif

static XSTATUS CreateCrid(XPUSH_CRID *crid, ULONG group_id, XTV_COLLECTION_TYPE collection_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    switch (collection_type)
    {
        case XTV_COLLECTION_TYPE_SERIES:
            sprintf((char*)crid->buf, "%s%lu",CRID_SERIES_START, group_id);
            xstatus = XSTATUS_OK;
        break;
#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
        case XTV_COLLECTION_TYPE_XPUSH:
            sprintf((char*)crid->buf, "%s%lu",CRID_XPUSH_START, group_id);
            xstatus = XSTATUS_OK;
        break;
#endif
        default:
            xstatus = XSTATUS_ERROR;
            break;
    }
    return xstatus;
}

/*
   BestEventFilterFunc
   ----------------------------

   This function's purpose is to return the index of the best event in
   pBestEventIndex.

   - The choice of events is found in info.

   - The program_id is passed if there is a program that was previously sent by the
     CRID Resolver and booked by the PSC. The booked program (program_id) should be
     compared with the one given in XResolve_Info and the best one signalled back to
     the signup manager.

   - Note that if the program_id sent in represents a program that is already on
     the disk (state = RECORDED) then this in considered to be the best event.


   - Return any old index in pBestEventIndex if they are all filtered out

     Best is defined as:
     1. If more than one showing remains, the earliest showing is selected.
 */


static XSTATUS BestEventFilterFunc(_in_  XSIGNUP_LIST_HANDLE signup_list_handle,
                                   _in_  XSIGNUP_HANDLE signup_handle,
                                   _in_  XRESOLVE_INFO *info,
                                   _in_  XPROGRAM_ID prog_id,
                                   _in_  XBOOL *continue_array,
                                   _in_  XULONG array_size,
                                   _out_ XULONG *pBestEventIndex)
{
    LOCATOR                 xtv_loc = {0};
    ULONG                   signup_prop_type = F_XBOOKING_TYPE_UNDEF;
    XSTATUS                 xstatus = XSTATUS_OK;
    XULONG                  array_index = 0;
    XULONG                  best_index = 0;
    XULONG                  ansi_time = 0;
    XULONG                  best_ansi_time  = 0xFFFFFFFF;
    XBOOL                   found_best;
    XULONG                  psc_ansi_start_time = 0;
    XEVENT_STATUS           xevent_status = E_XEVENT_STAT_ILLEGAL;
    XCATHANDLE              cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE             prog_handle = XPROGHANDLE_ILLEGAL;
    XTV_COLLECTION_TYPE     collection_type = XTV_COLLECTION_TYPE_NONE;
    XLOCATOR                tmp_xlocator = {{{0}}};
    MW_EVENT_REF            mw_event_ref    =   {0};
    XBOOL                   valid_event_id  =   XFALSE;
    LOCATOR                 push_locator = {0};


    cat_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    /* Get the signup prop to identify which is the type of sign up ( series, xpush, tbr )*/
    LPSSIGNUP_GetPropNumber (signup_list_handle, signup_handle, E_XSIGNUP_PROP_TYPE, &signup_prop_type);

    if (signup_prop_type & F_XBOOKING_TYPE_SERIES )
    {
        collection_type = XTV_COLLECTION_TYPE_SERIES;
    }

    for (array_index = 0; array_index < array_size; array_index++)
    {
        if (array_index < info->result.loc_info_size) /* make sure it is within bounds */
        {
            ansi_time = info->result.loc_info[array_index].start_time.time;
            found_best = XFALSE;

            /* Set the earliest event as the best one */
            if (ansi_time < best_ansi_time)
            {
            /* ULive01909001:CLONE of 1746291: [BDL/XPUSH]-   BestEventFilterFunc() in LPS, is NOT taking care of PUSH booking. */
            /* Adding the code to check whether the service type is recordable interactive in the case of push channel */
            /*  for XPUSH implementation  */
                if(XTV_COLLECTION_TYPE_XPUSH== collection_type)
                {

                    tmp_xlocator = info->result.loc_info[array_index].locator;
                    XMW_LOCATOR_ReadEvent (&tmp_xlocator, &valid_event_id, &mw_event_ref);

                    push_locator.loc.srv_ref.service_id = mw_event_ref.service_id;
                    push_locator.loc.srv_ref.transport_stream_id = mw_event_ref.transport_stream_id;
                    push_locator.loc.srv_ref.original_network_id    = mw_event_ref.original_network_id;

                    if (TRUE ==  LPSSIGNUP_IsPushService(&push_locator))
                    {
                        found_best = XTRUE;
                    }
                }
                if ( collection_type == XTV_COLLECTION_TYPE_SERIES)
                {
                    found_best = XTRUE;
                }
            }
            /* Set the new best variables */
            if (found_best == XTRUE)
            {
                best_index = array_index;
                best_ansi_time = ansi_time;
            }
        }
    }

    *pBestEventIndex = best_index;
    xtv_loc.loc.xtv_prog_id = prog_id;

    if(prog_id != XPROGRAM_ID_ILLEGAL)
    {
        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler (cat_handle, &xtv_loc, &prog_handle);
        if(xstatus == XSTATUS_OK)
        {
            xstatus  = LPSXCTLGSER_GetXTVEventStartTime(cat_handle,prog_handle, &psc_ansi_start_time);
#ifndef FEATURE_PPVR_SUPPORT
            xstatus |= LPSXCTLGSER_GetXTVPropEventStatus(cat_handle,prog_handle,(XULONG*) &xevent_status);
#else
            xstatus |= LPSXCTLGSER_GetXTVPropEventStatus(prog_id, (uint32_t *)&xevent_status);
#endif /* FEATURE_PPVR_SUPPORT */
            xstatus |= LPSXCTLGSER_FreeXTVEventProgramHandler(cat_handle,&prog_handle);
        }
    }
    else
    {
        xstatus = XSTATUS_NOT_INITIALIZED;
    }
    /* status will fail at this point if the prog_id is garbage i.e.does not represent a booked program */
    if (xstatus == XSTATUS_OK)
    {
        /* It is possible that the prog_id is better or the same as best_index, in which case return
           BEST_EVENT_IS_PROGRAM_ID. (But only if it is a different event)
         */

         if ( ( xevent_status == E_XEVENT_STAT_RECORDED )
               ||( xevent_status == E_XEVENT_STAT_RECORDING )
              ||( xevent_status == E_XEVENT_STAT_SUSPENDED_RECORDING ))
        {
            /* If the program is already on disk, then it is the best event. */
            *pBestEventIndex = BEST_EVENT_IS_PROGRAM_ID;
        }
        else if (((xevent_status == E_XEVENT_STAT_RECORD)
                ||(xevent_status == E_XEVENT_STAT_REMIND))
               &&(psc_ansi_start_time  <= best_ansi_time)
                )
        {
            /* If this is a prior booking of the event, it is the best */
            *pBestEventIndex = BEST_EVENT_IS_PROGRAM_ID;
        }
        else if ((xevent_status == E_XEVENT_STAT_PARTIAL_RECORDED)
                 || (xevent_status == E_XEVENT_STAT_PARTIAL_RECORDING))
        {
            if(collection_type == XTV_COLLECTION_TYPE_SERIES)
            {
                /* In case of series events, partially recording/ed event is the best. */
                *pBestEventIndex = BEST_EVENT_IS_PROGRAM_ID;
            }
        }
    }

    return XSTATUS_OK;
}

static void CheckGroupNameSignaling(XUCHAR* event_name_string,
                                    XBOOL *is_used)
{
    USHORT event_name_index = 0;
    USHORT lang_pref_len = 0;
    XBOOL is_unicode = XFALSE;
    XBOOL is_utf8 = XFALSE;
    XBOOL is_three_byte_delim = XFALSE;

    if (IsLanguagePrefix(event_name_string[event_name_index], &is_unicode, &lang_pref_len, &is_utf8))
    {
        event_name_index += lang_pref_len;
    }

    /*if series name start delimeter found then Group name signaling is used. CheckDelimiterType will return
               true if seriese name start delimeter found.*/
    *is_used = CheckDelimiterType(&event_name_string[event_name_index], is_unicode, &is_three_byte_delim);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " CheckGroupNameSignaling: ",
        "is_used = %d", *is_used));

}

static XSTATUS GetGroupNameFromSignup(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_tpe,
    _out_ XSTRING series_name)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;
    XSIGNUP_HANDLE      signup_handle   = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle =XSIGNUP_LIST_ILLEGAL;

    if (f_signup_db_ready_state == XSIGNUP_READY)
    {
        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_tpe);
        xstatus = LPSSIGNUP_FindById(xsignup_list_handle, signup_id, &signup_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetGroupNameFromSignup: ",
            "LPSSIGNUP_FindByIdLPSSIGNUP_FindById return xstatus = %d", xstatus));

        if(xstatus == XSTATUS_OK)
        {
            xstatus =  LPSSIGNUP_GetPropString(xsignup_list_handle, signup_handle,
                      E_XSIGNUP_PROP_SHORT_NAME, series_name);
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetGroupNameFromSignup: ",
            "f_signup_db_ready_state is not XSIGNUP_READY"));
    }
    return xstatus;
}

static STATUS ExtractGroupIdAndCollectionTypeFromCrid(_in_ XPUSH_CRID *crid,
                _out_ ULONG *group_id, _out_ XTV_COLLECTION_TYPE *collection_type)
{
    STATUS status = ERROR;
    UBYTE ptr_position = 0;

    if (crid->buf[8] == 'S')
    {
        status = OK;
        *collection_type = XTV_COLLECTION_TYPE_SERIES;
        ptr_position = 15; /* Group Id starts from 15th index in the buf for SERIES */
    }
    else if (crid->buf[8] == 'P')
    {
        status = OK;
        *collection_type = XTV_COLLECTION_TYPE_XPUSH;
        ptr_position = 13; /* Group Id starts from 13th index in the buf for XPUSH */
    }

    if (status == OK)
    {
        sscanf((const char *)&(crid->buf[ptr_position]),
                "%08lu", group_id);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ExtractGroupIdAndCollectionTypeFromCrid: ",
        "group_id[%ld] coll_type[%d] xstatus[%d]",
              *group_id, *collection_type, status));

    return status;
}

#ifdef FEATURE_PPVR_SUPPORT
static XSTATUS FindActiveSignupsFromSignupList(
                 _in_ XTV_COLLECTION_TYPE collection_type, _out_ XULONG *num_active_signups)
{
    DBP_CONTENT_REQUEST_RESULT      req_res = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_REQUEST             request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT              result = INITIALIZE_DBP_CONTENT_RESULT;
    XUCHAR filter_str[LPS_XFILTER_LIST_SQL_STR_LEN] = {0};
    XULONG xtv_filter_data = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_DP_FILTER_AppendCollectionType(collection_type, filter_str);
    LPS_DP_FILTER_AppendActiveSignupCheck(filter_str,xtv_filter_data);

    request.db_type = PVRDB_DB_TYPE_SIGNUP;
    req_res.request = &request;
    req_res.result = &result;
    req_res.request->filter_str = filter_str;

    xstatus = SYSTEM_STATUS_TO_XSTATUS(DBP_GetContentCountEx(&req_res));
    *num_active_signups = req_res.result->total_available_results;
    return xstatus;
}
#else
static XSTATUS FindActiveSignupsFromSignupList(
                 _in_ XTV_COLLECTION_TYPE collection_type, _out_ XULONG *num_active_signups)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG signup_id = 0;
    ULONG expiration_date = 0;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_HANDLE new_signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = 0;
    XBOOL signUpMatchForCollectionType = FALSE;
    XTV_COLLECTION_TYPE element_collection_type = XTV_COLLECTION_TYPE_NONE;
    ULONG signup_prop_type = 0;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindActiveSignupsFromSignupList ",
        "collection_type[%d]", collection_type));

    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(collection_type);

    /* Search through the items in the sign-up list and find the first sign-up handle */
    xstatus = LPSSIGNUP_FindFirst (xsignup_list_handle, &signup_handle);

    while (XSTATUS_OK == xstatus)
    {
         xstatus = LPSSIGNUP_GetPropNumber (xsignup_list_handle, signup_handle, E_XSIGNUP_PROP_TYPE, &signup_prop_type);
         element_collection_type = LPSSIGNUP_ExtractCollectionType(&signup_prop_type);
         switch ( collection_type)
         {
             case XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE:
	      case XTV_COLLECTION_TYPE_SERIES:
	      case XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE:
	      {
                 /* caseXTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE:
                 To Get all Signups of Type series and Manual together
                     Signups are of Type Series , Manual , CSER
                 Hence for this case if signup is of type series or manual ,  add to the count

                 Currently EPGE_MAX_NUM_COLLECTION_SIGNUP defines the total no of signups allowed together
                 of series and Manual recurrence , hence when request is to check only series or only manual recurrence
                 still return total active signup as sum of of sereis and recurrence*/
               if( ( element_collection_type == XTV_COLLECTION_TYPE_SERIES ) ||  ( element_collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE ))
               {
                     signUpMatchForCollectionType = TRUE;
                     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindActiveSignupsFromSignupList :",
                     "element_collection_type[%d]", element_collection_type));
               }
		   break;
         }
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    	      case XTV_COLLECTION_TYPE_CSER:
                 if (element_collection_type == XTV_COLLECTION_TYPE_CSER)
                 {
                     signUpMatchForCollectionType = TRUE;
                     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindActiveSignupsFromSignupList :",
                     "element_collection_type[%d]", element_collection_type));
                 }
		   break;
#else
            case XTV_COLLECTION_TYPE_CSER:
                break;
#endif
#ifdef FEATURE_XPUSH
             case XTV_COLLECTION_TYPE_XPUSH:
	      {
                 if (element_collection_type == XTV_COLLECTION_TYPE_XPUSH)
      	  {
      	       signUpMatchForCollectionType = TRUE;
              LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindActiveSignupsFromSignupList :",
              "element_collection_type[%d]", element_collection_type));
      	  }
		   break;
              }
#else
             case XTV_COLLECTION_TYPE_XPUSH:
                break;
#endif

             case XTV_COLLECTION_TYPE_NONE:
                break;
         }
    	  if ( signUpMatchForCollectionType)
    	  {
  	       /* Get the sign-up id */
              xstatus = LPSSIGNUP_GetPropNumber(xsignup_list_handle, signup_handle,
              E_XSIGNUP_PROP_ID, &signup_id);

  	       xstatus = LPS_API_XSignupGetPropNumber(signup_id, collection_type,
  	       XTV_PROP_EXPIRATION_DATE_MASK, &expiration_date);

      	       /* expiration_date == 0, implies that the signup doesn't expire(infinite expiry time)*/
      	       if ((expiration_date == 0) || (FALSE == LPS_TIMEUTIL_IsTimeExpired(expiration_date)))
      	       {
      	            (*num_active_signups)++;
              }
		signUpMatchForCollectionType = FALSE;
         }
         /* Find the next sign-up handle from the signup list */
         xstatus = LPSSIGNUP_FindNext (xsignup_list_handle, signup_handle,&new_signup_handle);
         signup_handle = new_signup_handle;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FindActiveSignupsFromSignupList :",
        "xstatus[%d]", xstatus));
    return xstatus;
}
#endif

/* @brief : Is event part of XPUSH service */
XBOOL LPSSIGNUP_IsPushService(LOCATOR* event_locator)
{
    XBOOL               is_push_service         = FALSE;
    LOCATOR             push_locator            = {0};
    SERVICE_CHANNEL_NUM client_channel_no       = 0;
    DVB_SERVICE_INFO    service_info            = {0};
    STATUS              status                  = ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "IsPushService", "Entry"));

    push_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    push_locator.loc.srv_ref.service_id = event_locator->loc.evt_ref.service_id;
    push_locator.loc.srv_ref.transport_stream_id = event_locator->loc.evt_ref.transport_stream_id;
    push_locator.loc.srv_ref.original_network_id = event_locator->loc.evt_ref.original_network_id;

    LPS_MSG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "IsPushService",
             "service_id [%d], transport_stream_id [%d], original_network_id [%d]",
             event_locator->loc.evt_ref.service_id,
             event_locator->loc.evt_ref.transport_stream_id,
             event_locator->loc.evt_ref.original_network_id));

    status = LPSSERVICE_GetDVBServiceInfo(&push_locator, &service_info);

    if (status == OK)
    {
        /*ULive00674650 The Evolution generic solution to identify an xpsuh service is through the pseudo channel
               number only. So the logic identifying an push service with service mask has been removed */
        client_channel_no = CLIENT_GetPushPsuedoChannelNumber();

        LPS_MSG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "IsPushService",
                 "client_channel_no = [%d] and service_info.pseudo_ch = [%d]",
                 client_channel_no, service_info.pseudo_ch));

        if (service_info.pseudo_ch >= client_channel_no)
        {
            is_push_service = TRUE;
        }
#ifdef FEATURE_BDL
        if (is_push_service == FALSE)
        {
             /* Check if it is BDL service type */
            if (service_info.serv_type == SRVC_TYPE_BROADCASTER_DOWNLOAD)
            {
                is_push_service = TRUE;
            }
        }
#endif
    }

    LPS_MSG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "IsPushService", "is_push_service = [%d]", is_push_service));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
                   "IsPushService", "Exit"));
    return is_push_service;
}

