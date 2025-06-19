/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*           Test line pls. ignore this                                        *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Application utilities                               *
*  File Name           :  AppBase.c                                           *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Utilities                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.20  $$Author:   latishg  $$Date:   Apr 27 2007 19:27:54  $  *
*                                                                             *
******************************************************************************/


#include <stdio.h>
#include <stdarg.h>
#include<string.h>
#include <time.h>
#include <ctype.h>
#include "type.h"
#include "device.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/* XTV includes    */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicaprv.h"
#include "apixdbg.h"
#include "content_util.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Interactive Headers */
#include "appmgrevent.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS */
#include "lpsapi_util.h"
#include "lpsapi_init.h"
#include "lpsapi_corestubs.h"

/* Application includes */
#include "appevent.h"
#include "appbase.h"
#include "istorage.h"
#include "corestubs.h"
#include "ctype.h"
#include "dvbsim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "applog.h"
#include "states.h"

#include "storage_api.h"
#include "parental.h"
#include "videoguard.h"
#ifdef FEATURE_PERIODIC_REBOOT
#include "periodicreboot.h"
#endif

#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_APPBASE_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

#define NUMTIMERS   (15)
#define END_OF_DAY  (86400)
#define INVALID_TIMER_ID  (0xFFFFFFFF)
#define INVALID_TIME 0
#define MAX_ELEMENTS_POWER_TABLE (7)
/* The client handle is generated in the byte order like "0xFF-ClientId-0xFF-ClientIndex".
   Here the client Index is the index in the f_alarm_client_data[]. */
#define GENERATE_CLIENT_HANDLE(client_id, client_index) ( ((client_id + 0xFF00) << 16) + (client_index + 0xFF00) )
/* Get the client Identification from the client handle which is 3rd byte. */
#define GET_CLIENT_ID(client_handle) ( (client_handle & 0x00FF0000) >> 16)
/* Get the client Index value from the client handle which is 1st byte. */
#define GET_CLIENT_INDEX(client_handle) ( client_handle & 0x000000FF )

#define IS_HEX(c)   (isdigit(c) || ((tolower(c)>='a') && (tolower(c)<='f')))

#define HEX_TO_DEC(c)   (isdigit(c) ? (c-'0') : ((tolower(c)-'a')+10))

#define IS_UTF8_CONTINUING_CHAR(CHAR)   ((CHAR & 0xC0U) == 0x80)

#define MAX_OBJECT_ID_STR_LEN   (17)

#define MAX_UDN_LEN   (42)

#define PROG_ID_PREFIX   "XPRG:"

/* 3F -> 0011 1111(6 bits) used for fetching 6 bits */
#define APPBASE_64_MASK         (0x3F)
#define APPBASE_64_PADDING      '='

/* UTF8 check specific macros */
#define IS_ASCII_CHAR(ch) (ch == 0x09 || ch == 0x0A || ch == 0x0D || (0x20 <= ch && ch <= 0x7E))
#define IS_NON_OVERLONG_BYTES(ch1, ch2) ((0xC2 <= ch1 && ch1 <= 0xDF) && (0x80 <= ch2 && ch2 <= 0xBF))
#define IS_EXCLUDING_OVERLONG(ch1, ch2, ch3) (ch1 == 0xE0 && (0xA0 <= ch2 && ch2 <= 0xBF) && (0x80 <= ch3 && ch3 <= 0xBF))
#define IS_STRAIGHT_3_BYTES(ch1, ch2, ch3) (((0xE1 <= ch1 && ch1 <= 0xEC) || ch1 == 0xEE || ch1 == 0xEF) && (0x80 <= ch2 && ch2 <= 0xBF) && (0x80 <= ch3 && ch3 <= 0xBF))
#define IS_EXCLUDING_SURROGATES(ch1, ch2, ch3) (ch1 == 0xED && (0x80 <= ch2 && ch2 <= 0x9F) && (0x80 <= ch3 && ch3 <= 0xBF))
#define IS_PLANES_1_3(ch1, ch2, ch3, ch4) (ch1 == 0xF0 && (0x90 <= ch2 && ch2 <= 0xBF) && (0x80 <= ch3 && ch3 <= 0xBF) && (0x80 <= ch4 && ch4 <= 0xBF))
#define IS_PLANES_4_15(ch1, ch2, ch3, ch4) ((0xF1 <= ch1 && ch1 <= 0xF3) && (0x80 <= ch2 && ch2 <= 0xBF) && (0x80 <= ch3 && ch3 <= 0xBF) && (0x80 <= ch4 && ch4 <= 0xBF))
#define IS_PLANES_16(ch1, ch2, ch3, ch4) (ch1 == 0xF4 && (0x80 <= ch2 && ch2 <= 0x8F) && (0x80 <= ch3 && ch3 <= 0xBF) && (0x80 <= ch4 && ch4 <= 0xBF))

typedef struct
{
    ULONG timer_id;
    BOOLEAN is_timer_proc_called;
}TIMER_PROC_CALLBACK;

static TIMER_PROC_CALLBACK proc_callback = {INVALID_TIMER_ID, FALSE};

static TIMEUTIL_TIMER *f_timers[NUMTIMERS];
static TIMER_NODE *f_timerlist_head = NULL;
static TIMER_ITVEXIT_DATA f_timer_itv_exit_data = {INVALID_TIMER_ID};
/* Used for when no signal exists,so no time can be obtained */
static USHORT           secondCount = 0;
static USHORT           dayCount= MJD_01JAN1970;

/*Varables for holding the Logs information */
static char f_file_name[MAX_FILE_NAME_SIZE]     = {0};
static char f_func_name[MAX_FUNC_NAME_SIZE]     = {0};
static ULONG f_line_no           = 0;
static ULONG f_severity_flags    = 0;
static UBYTE f_comp_id           = 0;

/*This is the count of secs passed from the Engine boots up. it will incremented only
in Second Handler for Every TICKS sec */
static ULONG f_time_from_bootup = 0;
/*This holds the previous system time from the momement box has valid system time*/
static ULONG f_previous_time = INVALID_TIME;

/* This is the index of array till the timer are allocated */
static UBYTE f_previous = 0;

/******** Alarm Timer static varaibles ******/
/* Alarm clients data */
static ALARM_CLIENT_DATA f_alarm_client_data[APPMGR_MAX_ALARM_CLIENTS] = {{0,0,NULL,0,INVALID_CLIENT_ID}};
/* The system ticks when the last alarm call is made to the M/w */
static ULONG f_last_ticks = 0;
/* Varaible to hold Alarm call back context */
static UBYTE f_is_in_alarm_cbk_context = 0;

/* Base 64 data and its size info */
typedef struct _BASE64_BYTE_STRING_ {
    int base64_str_size;
    UBYTE *base64_str_ptr;
} BASE64_BYTE_STRING;

/* Varibable used for bae64 encoding/decoding */
static const BYTE f_app_base64_mapping[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/*********************Static Functions Declarations****************************/
static void TIMERUTIL_Callback(_in_ ULONG timer_id, _in_ TAG user_data);

static void NotifyExpiredAlarm(UBYTE client_index);

static BOOLEAN IsAlarmClientRegistered(UBYTE client_id);

static char * parse_fileName(const char* szFilename);

extern void InteractiveSendRs232Info(UBYTE *debug_str);

static LONG UpdateTimeFromBootup(void);

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
static void ConvertEngOriginTypeToCUSource(_in_ CONTENT_ORIGIN_TYPE origin_type,
            _out_ CU_CONTENT_SOURCE* content_source);

static STATUS DecodeIntDataFromBuffer(UBYTE *buffer, const UBYTE *data_prefix, ULONG *data);

#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

static STATUS ClearAllMiliSecondTimers(void);
static void ClearAllSecondTimers(void);

/*Rtc Timer notification callback*/
static RTCTimerHandler f_notify_rtc_timer_expiry_cb= NULL;
static void RTCTimerExpiryProc(_in_ TAG user_data);
static void CompareLocator(_in_ LOCATOR *loc_1, _in_ LOCATOR *loc_2, _out_ BOOLEAN *is_equal);
static void CompareLocatorEx(_in_ LOCATOR *loc_1, _in_ LOCATOR *loc_2, _out_ BOOLEAN *is_equal);
static BOOLEAN IsContinuingUTF8Chars(_in_ UBYTE     *utf8_string,
                                     _in_ USHORT    utf8_string_len,
                                     _in_ UBYTE     num_continuing_bytes);

static BOOLEAN ConvertFromHexaToByteArray(_in_ const UBYTE *src_in_hex,
                                    _out_ BASE64_BYTE_STRING *bytes64_data);

static void ConvertByteArrayToBase64(_in_ BASE64_BYTE_STRING bytes,
                                    _out_ UBYTE *base64_ptr, _out_ USHORT *dest_length);

/*********************External Functions declaration ******************************/
#ifdef FEATURE_QR_ENCODING
extern unsigned int MillerShuffleAlgo_a(unsigned int inx, unsigned int shuffleID, unsigned int listSize);
#endif

/*********************External Functions exposed******************************/
void ENGAPIAppbaseSetRtcTimerExpiryHandler(_in_ RTCTimerHandler handler)
{
    EPGE_DBG(("ENGAPIAppbaseSetRtcTimerExpiryHandler:: RtcTimerExpiryCallbackHandler = 0x%x",
              handler));
    f_notify_rtc_timer_expiry_cb = handler;
}

/* Proc to execute on timeout of RTCTimer */
static void RTCTimerExpiryProc(_in_ TAG user_data)
{
    ULONG timer_id = proc_callback.timer_id;
    APP_RTC_TIMER_USERDATA *rtc_timer_user_data = (APP_RTC_TIMER_USERDATA *)user_data;

    if(f_notify_rtc_timer_expiry_cb != NULL)
    {
        EPGE_DBG(("RTCTimerExpiryProc : notifying Timer Expiry to EPG"));
        f_notify_rtc_timer_expiry_cb(timer_id);
    }
    else if((ENGAPIStatesGetApplicationType() == A_ITV) && (rtc_timer_user_data != NULL) && (rtc_timer_user_data->is_itv_exit_required == TRUE))
    {
        ENGAPIAppStateSetLastITVExitEvent(AP_EV_MISC_TIMER_EXPIRED);
        f_timer_itv_exit_data.timer_id = timer_id;
        EPGE_DBG(("RTCTimerExpiryProc : InteractiveApp is Active... existing Interactive"));
        ApplicationExitInteractive();
    }
    APIFree(user_data);
}

/* API to retrieve the last itv exit tiemr info */
STATUS ENGAPIAppbaseGetItvExitTimerInfo(_out_ TIMER_ITVEXIT_DATA *itv_exit_timer_info)
{
    STATUS status = ERROR;

    if(itv_exit_timer_info != NULL)
    {
        if(f_timer_itv_exit_data.timer_id != INVALID_TIMER_ID)
        {
            *itv_exit_timer_info = f_timer_itv_exit_data;
            status = OK;
        }
    }
    EPGE_DBG(("ENGAPIAppbaseGetItvExitTimerInfo:: status[%d]", status));
    return status;
}

/*API to start RTC Timer*/
STATUS ENGAPIAppbaseStartRtcTimer(_out_ ULONG *timer_id, _in_ ULONG delay,_in_ TAG user_data, USHORT user_data_length)
{
    STATUS status = OK;
    TAG rtc_user_data = NULL;

    if (delay == 0)
    {
        status = ERROR;
        return status;
    }
    if(user_data != NULL)
    {
        rtc_user_data = APIMalloc( user_data_length);
        if(rtc_user_data != NULL)
        {
            memset(rtc_user_data,0,sizeof(user_data_length));
            memcpy(rtc_user_data, user_data,  user_data_length);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIAppbaseStartRtcTimer: APIMAlloc() Failed!!!!"));
            status = ERROR;
        }
    }

    if(status == OK)
    {
        status = TIMERUTIL_StartTimer(timer_id, delay, (TIMER_CALLBACK)RTCTimerExpiryProc,rtc_user_data);
        if(status != OK)
        {
            APIFree(rtc_user_data);
            EPGE_ERROR_DBG(("ENGAPIAppbaseStartRtcTimer:: Failed to Start Timer"));
        }
    }

    EPGE_DBG(("ENGAPIAppbaseStartRtcTimer:: TIMERUTIL_StartTimer return timer_id[%lu] status[%d]", *timer_id, status));
    return status;
}

/* Stops RTC Timer */
STATUS ENGAPIAppbaseStopRtcTimer(_in_ ULONG timer_id)
{
    STATUS status = ERROR;
    TAG rtc_user_data = NULL;

    if (timer_id != INVALID_TIMER_ID)
    {
        status = TIMERUTIL_GetUserData(timer_id, &rtc_user_data);
        if(status == OK)
        {
            APIFree(rtc_user_data);
        }
        else
        {
            EPGE_DBG(("ENGAPIAppbaseStopRtcTimer::user data is NULL for the given timer_id[%lu]\n", timer_id));
        }
        status = TIMERUTIL_StopTimer(timer_id);
        EPGE_DBG(("ENGAPIAppbaseStopRtcTimer[APIClearTimer timer_id = %ld status = %d]", timer_id, status));
    }

    EPGE_DBG(("ENGAPIAppbaseStopRtcTimer:: TIMERUTIL_StopTimer return status : %d",status));
    return status;
}


STATUS
        ENGAPIAppBaseEqualLocator(_in_ LOCATOR *loc_1, _in_ LOCATOR *loc_2, BOOLEAN *is_equal)
    {
        STATUS              status              = ERROR         ;
        EPGE_ENTRY_DBG((" ENGAPIAppBaseEqualLocator "));

        if((loc_1 != NULL) && (loc_2 != NULL) && (is_equal != NULL))
        {
            status = OK;
        }
        else
        {
            EPGE_EXIT_DBG(("ENGAPIAppBaseEqualLocator: NULL Pointer Passed"));
            return ERROR;
        }

        *is_equal = FALSE;

#ifdef REFACTOR_LOCATOR_COMPARISON
        /* Already we had to consider two FD during locator and in SI over IP context, one more FD was needed.
        Instead of adding the third FD, the code is cleanedup as below */
        CompareLocatorEx(loc_1,loc_2,is_equal);
#else
        if( (loc_1->loc_type == loc_2->loc_type) &&
            (loc_1->origin_type == loc_2->origin_type))
        {
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            /* Compare only the content Identifier's of the locators, if both the locators under
               comparision has content identifier's otherwise dont compare content identifier's */
            if ((loc_1->content_identifier[0] != '\0') && (loc_2->content_identifier[0] != '\0'))
            {
                /* Compare the content Identifier's of the locators. */
                EPGE_DBG(("ENGAPIAppBaseEqualLocator: loc_1->content_identifier = [%s], loc_2->content_identifier = [%s]",
                            loc_1->content_identifier, loc_2->content_identifier));
                if (strncmp((const char*)loc_1->content_identifier, (const char*)loc_2->content_identifier,
                    EPGE_MAX_LOCATOR_URI_LENGTH) == 0)
                {
                    *is_equal = TRUE;
                }
            }
            else
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
            {
                CompareLocator(loc_1,loc_2,is_equal);
            }
        }
#endif
        EPGE_DBG(("ENGAPIAppBaseEqualLocator *is_equal = %d ",*is_equal));
        EPGE_EXIT_DBG((" ENGAPIAppBaseEqualLocator status = %d",status));
        return status;
    }

static void CompareLocatorEx(_in_ LOCATOR *loc_1, _in_ LOCATOR *loc_2, _out_ BOOLEAN *is_equal)
{
    /* Only CompareLocator() is not enough since group events are not handled inside CompareLocator() API.
    For group events it is required to check the content identifier. */

    /* Compare only the content Identifier's of the locators, if both the locators under
    comparision has content identifier's otherwise dont compare content identifier's */
    if ((loc_1->content_identifier[0] != '\0') && (loc_2->content_identifier[0] != '\0'))
    {
        /* Compare the content Identifier's of the locators. */
        EPGE_DBG(("CompareLocatorEx: loc_1->content_identifier = [%s], loc_2->content_identifier = [%s]",
                    loc_1->content_identifier, loc_2->content_identifier));
        if (strncmp((const char*)loc_1->content_identifier, (const char*)loc_2->content_identifier,
            EPGE_MAX_LOCATOR_URI_LENGTH) == 0)
        {
            *is_equal = TRUE;
        }
        /*Content identifier for OOB Events is different and it has (content id, instance id and othe identifier).
        When we book those events for reminder then the locator which we create will not be having content idetifier and
        as content identifier is null, on deserialisation engine create content identifier by using content util API's,
        during this content identifier is LEL And this is not same as LEC which is created by cmdc.
        Hence in this case we need to compare the dvb qudraplets.*/
        else if (loc_1->origin_type == ORIGIN_TYPE_LOCAL)
        {
            CompareLocator(loc_1,loc_2,is_equal);
        }
    }
    else
    {
        CompareLocator(loc_1,loc_2,is_equal);
    }
}

static void CompareLocator(_in_ LOCATOR *loc_1, _in_ LOCATOR *loc_2, _out_ BOOLEAN *is_equal)
{
    switch(loc_1->loc_type)
    {
        case LOCATOR_TYPE_DVB_SERVICE:
        case LOCATOR_TYPE_DVB_REF_SERVICE:
                EPGE_DBG(("CompareLocator [LOCATOR_TYPE_DVB_SERVICE]"));
                *is_equal = APPBASE_CompareDVBServiceRef(&(loc_1->loc.srv_ref),&(loc_2->loc.srv_ref));
                EPGE_DBG(("CompareLocator loc1[%d %d %d] loc2[%d %d %d]",loc_1->loc.srv_ref.original_network_id,loc_1->loc.srv_ref.transport_stream_id,loc_1->loc.srv_ref.service_id,loc_2->loc.srv_ref.original_network_id,loc_2->loc.srv_ref.transport_stream_id,loc_2->loc.srv_ref.service_id));
            break;

        case LOCATOR_TYPE_DVB_EVENT:
        case LOCATOR_TYPE_DVB_REF_EVENT:
                EPGE_DBG(("CompareLocator [LOCATOR_TYPE_DVB_EVENT]"));
                *is_equal = APPBASE_CompareDVBEventRef(&(loc_1->loc.evt_ref),&(loc_2->loc.evt_ref));
                EPGE_DBG(("CompareLocator loc1[%d %d %d %d] loc2[%d %d %d %d]",loc_1->loc.evt_ref.event_id,loc_1->loc.evt_ref.original_network_id,loc_1->loc.evt_ref.service_id,loc_1->loc.evt_ref.transport_stream_id,loc_2->loc.evt_ref.event_id,loc_2->loc.evt_ref.original_network_id,loc_2->loc.evt_ref.service_id,loc_2->loc.evt_ref.transport_stream_id));
            break;

        case LOCATOR_TYPE_XTV_EVENT:
                EPGE_DBG(("CompareLocator [LOCATOR_TYPE_XTV_EVENT]"));
                *is_equal =
                    (BOOLEAN)((loc_1->loc.xtv_prog_id == loc_2->loc.xtv_prog_id));
                EPGE_DBG(("CompareLocator loc1[%d] loc2[%d]",loc_1->loc.xtv_prog_id,loc_2->loc.xtv_prog_id));
            break;
        case LOCATOR_TYPE_IP_EVENT:
                EPGE_DBG(("CompareLocator [LOCATOR_TYPE_IP_EVENT]"));
                *is_equal =
                (BOOLEAN)((loc_1->loc.ip_evt_loc.catalogue_id == loc_2->loc.ip_evt_loc.catalogue_id) &&
                (loc_1->loc.ip_evt_loc.programme_id == loc_2->loc.ip_evt_loc.programme_id) &&
                (loc_1->loc.ip_evt_loc.group_programme_id == loc_2->loc.ip_evt_loc.group_programme_id));
                EPGE_DBG(("CompareLocator loc1[%d %d %d ] loc2[%d %d %d ]",loc_1->loc.ip_evt_loc.catalogue_id,loc_1->loc.ip_evt_loc.programme_id,loc_1->loc.ip_evt_loc.group_programme_id,loc_2->loc.ip_evt_loc.catalogue_id,loc_2->loc.ip_evt_loc.programme_id,loc_2->loc.ip_evt_loc.group_programme_id));
            break;
                /* Add the Other Locator type implementation */

        default:
                EPGE_ERROR_DBG(("Unknown Loc Type = %ul",loc_1->loc_type));
            break;
    }
}

STATUS
    ENGAPIAppBaseGetCurrentUTCTimeAsLong(_out_ ULONG *ansi_time)
    {
        STATUS          status          = ERROR         ;
        NDS_TIME        nds_time        = {0}           ;
        EPGE_ENTRY_DBG((" ENGAPIAppBaseGetCurrentUTCTimeAsLong"));

        if(ansi_time != NULL)
        {
            TIMEUTIL_GetUtcNdsCurrentTime(&nds_time);

            status = APINdsTimeToAnsiTimeType(&nds_time, ansi_time);
            EPGE_DBG(("ENGAPIAppBaseGetCurrentUTCTimeAsLong[APINdsTimeToAnsiTimeType status = %d ansi_time = %d] ",status, *ansi_time));
        }
        EPGE_EXIT_DBG((" ENGAPIAppBaseGetCurrentUTCTimeAsLong status = %d",status));
        return status;
    }

STATUS
    ENGAPIAppBaseGetCurrentLocalTimeAsLong(_out_ ULONG *ansi_time)
    {
        STATUS          status          = ERROR         ;
        NDS_TIME        nds_time        = {0}           ;

        EPGE_ENTRY_DBG((" ENGAPIAppBaseGetCurrentLocalTimeAsLong "));
        if(ansi_time != NULL)
        {
            status = APIGetLocalNdsCurrentTime(&nds_time);
            EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APIGetLocalNdsCurrentTime status =%d ansi_time = %d]",status,*ansi_time));
            if (status != OK)
            {
                nds_time.mjd =  dayCount;
                nds_time.mutc = secondCount;
            }

            status = APINdsTimeToAnsiTimeType(&nds_time, ansi_time);
            EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APINdsTimeToAnsiTimeType status %d ansi_time = %d] ",status,*ansi_time));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[NULL Pointer Passed] "));
        }

        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[ ansi_time = %d status = %d]",*ansi_time,status));

        EPGE_EXIT_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong"));
        return status;
    }

STATUS
    ENGAPIAppBaseConvertUTCTimeToLocalTimeInLong(_in_ ULONG utc_ansi_time, _out_ ULONG *local_ansi_time)
    {
        STATUS          status          = ERROR         ;
        NDS_TIME        nds_time        = {0}           ;

        EPGE_ENTRY_DBG((" ENGAPIAppBaseConvertUTCTimeToLocalTimeInLong"));

        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong [utc_ansi_time = %d]",utc_ansi_time));

        status = APIAnsiTimeTypeToNdsTime(&utc_ansi_time, &nds_time);
        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APIAnsiTimeTypeToNdsTime status = %d] ",status));

        status = APIConvertUtcTimeToLocalTime(&nds_time);
        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APIConvertUtcTimeToLocalTime status = %d] ",status));

        status = APINdsTimeToAnsiTimeType(&nds_time, local_ansi_time);
        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APINdsTimeToAnsiTimeType status = %d local_ansi_time = %d] ",status, *local_ansi_time));

        EPGE_EXIT_DBG((" ENGAPIAppBaseConvertUTCTimeToLocalTimeInLong status = %d",status));
        return status;

    }

STATUS
    ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong(_in_ ULONG local_ansi_time, _out_ ULONG *utc_ansi_time)
    {
        STATUS          status          = ERROR         ;
        NDS_TIME        nds_time        = {0}           ;

        EPGE_ENTRY_DBG(("ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong"));

        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[ local_ansi_time = %d]",local_ansi_time));

        status = APIAnsiTimeTypeToNdsTime(&local_ansi_time, &nds_time);
        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APIAnsiTimeTypeToNdsTime status = %d] ",status));

        status = APIConvertLocalTimeToUtcTime(&nds_time);/* get local */
        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APIConvertLocalTimeToUtcTime status = %d] ",status));

        status = APINdsTimeToAnsiTimeType(&nds_time, utc_ansi_time);
        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APINdsTimeToAnsiTimeType utc_ansi_time = %d] ",utc_ansi_time));

        EPGE_EXIT_DBG(("ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong[APINdsTimeToAnsiTimeType status = %d] ",status));

        return status;

    }

BOOLEAN
    ENGAPIAppBaseIsLocalTimeValid(_in_ ULONG local_ansi_time)
    {
        BOOLEAN     retval      = FALSE     ;
        STATUS      status      = ERROR     ;
        NDS_TIME    nds_time    = {0}       ;

        EPGE_DBG(("ENGAPIAppBaseIsLocalTimeValid[ local_ansi_time = %d]",local_ansi_time));

        status = APIAnsiTimeTypeToNdsTime(&local_ansi_time, &nds_time);
        EPGE_DBG(("ENGAPIAppBaseIsLocalTimeValid[APIAnsiTimeTypeToNdsTime status = %d] ",status));

        status = APIConvertLocalTimeToUtcTime(&nds_time);
        if(status == OK)
        {
            retval = TRUE;
        }
        EPGE_DBG(("ENGAPIAppBaseIsLocalTimeValid[APIConvertLocalTimeToUtcTime status = %d] ",status));

        EPGE_DBG(("ENGAPIAppBaseIsLocalTimeValid: return value: %u", retval));

        return retval;
    }

STATUS
    ENGAPIAppBaseConvertAnsiTimeToAnsiTM(_in_ ULONG ansi_time, _out_ ANSI_TIME *ansi_tm)
    {
        STATUS          status          = ERROR         ;
        NDS_TIME        nds_time        = {0}           ;

        EPGE_ENTRY_DBG(("ENGAPIAppBaseConvertAnsiTimeToAnsiTM "));
        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong [ansi_time = %d ]",ansi_time));

        status = APIAnsiTimeTypeToNdsTime(&ansi_time, &nds_time);
        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APIAnsiTimeTypeToNdsTime status = %d] ",status));

        status = APIConvertNdsTimeToAnsiTime(&nds_time, (struct tm *)ansi_tm);
        EPGE_DBG(("ENGAPIAppBaseGetCurrentLocalTimeAsLong[APIAnsiTimeTypeToNdsTime status = %d] ",status));


        EPGE_EXIT_DBG((" ENGAPIAppBaseConvertAnsiTimeToAnsiTM status = %d",status));
        return status;

    }


/* Returns the component id of the ENGINE component */
UBYTE
    ENGAPI_GetEngineXDebugComponentId()
{
    return g_epge_comp_id;
}

ULONG
    ENGAPIAppBaseConvertMJDToUTC(_in_ USHORT mjd)
{
    NDS_TIME        nds_time;
    ULONG           utc_date;
    STATUS          status =ERROR;
    EPGE_ENTRY_DBG(("ENGAPIAppBaseConvertMJDToUTC"));
    nds_time.mjd = mjd;
    nds_time.mutc = 0;

    status = APINdsTimeToAnsiTimeType(&nds_time, &utc_date);
    EPGE_DBG(("ENGAPIAppBaseConvertMJDToUTC[APINdsTimeToAnsiTimeType status = %d utc_date =%d]", status,utc_date ));
    EPGE_EXIT_DBG(("ENGAPIAppBaseConvertMJDToUTC"));
    return utc_date;
}

/* Convert date in MJD format to YYMMDD format */
STATUS ENGAPIAppBaseConvertMJDToYYMMDDString(_in_ ULONG date, _out_ UBYTE *string_date)
{
    STATUS status = ERROR;
    ULONG utc_date = 0;
    ANSI_TIME ansi_time = {0};

    EPGE_ENTRY_DBG(("ENGAPIAppBaseConvertMJDToYYMMDDString"));

    if (string_date != NULL)
    {
        utc_date = ENGAPIAppBaseConvertMJDToUTC(date);
        status = ENGAPIAppBaseConvertAnsiTimeToAnsiTM(utc_date, &ansi_time);

        if (status == OK)
        {
            /* In MJD date starts from 1900, hence 0 means year 1900 */
            ansi_time.tm_year += 1900;
            ansi_time.tm_mon += 1;

            (void)sprintf((char *)string_date,"%d-%02d-%02d", ansi_time.tm_year,ansi_time.tm_mon,ansi_time.tm_mday);

            EPGE_DBG(("ENGAPIAppBaseConvertMJDToYYMMDDString: MJD:%d date: %s",date, string_date));
        }
    }
    EPGE_EXIT_DBG(("ENGAPIAppBaseConvertMJDToYYMMDDString"));

    return status;
}

/*Function to get string lenght.It does not include the NULL terminator in length*/
STATUS ENGAPIAppBaseStrLen(_in_ const UBYTE *string, _out_ USHORT *length)
{
    STATUS  status          = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAppBaseStrLen"));
    EPGE_DBG(("ENGAPIAppBaseStrLen: Input: string = %s", string));

    if ((string != NULL) && (length != NULL))
    {
        status = APIStrLen(string, length);
        EPGE_DBG(("ENGAPIAppBaseStrLen:APIStrLen: *length = %d,status = %d",*length,status));

        /*APIStrLen includes null terminator also in string length so
          excluding null terminator from length */
        *length = *length - 1;
    }
    EPGE_EXIT_DBG(("ENGAPIAppBaseStrLen:status[%d]", status));
    return status;
}

#ifdef FILTER_EMPHASIS_FROM_SVC_NAME
/* Get the long service name from the actual service */
STATUS ENGAPIAppBaseGetLongString(_in_ UBYTE *src_buffer,
        _in_ USHORT src_buffer_len, _out_ UBYTE *dest_buffer, _out_ USHORT *dest_buffer_len)
{
    STATUS status = OK;
    USHORT long_str_len = 0;
    USHORT serv_len_cnt = 0;

    EPGE_ENTRY_DBG(("ENGAPIAppBaseGetLongString"));

    if (NULL == src_buffer ||
        NULL == dest_buffer || NULL == dest_buffer_len || src_buffer_len == 0)
    {
        EPGE_EXIT_DBG((" ENGAPIAppBaseGetLongString status = %d", status));
        return ERROR;
    }

    EPGE_DBG(("ENGAPIAppBaseGetLongString DVB_CODE[0x%x] str_size[%d]",
            *src_buffer,
            src_buffer_len));

    switch(src_buffer[0])
    {
        case DVB_UNICODE_PRE:
        {
            dest_buffer[long_str_len] = src_buffer[serv_len_cnt];
            ++long_str_len;
            ++serv_len_cnt;

            while ((serv_len_cnt < src_buffer_len) &&
                (src_buffer[serv_len_cnt] != 0x00 || src_buffer[serv_len_cnt+1] != 0x00))
            {
                if (!((src_buffer[serv_len_cnt] == 0x00 && src_buffer[serv_len_cnt+1] == 0x86) ||
                    (src_buffer[serv_len_cnt] == 0x00 && src_buffer[serv_len_cnt+1] == 0x87)))
                {
                    dest_buffer[long_str_len] = src_buffer[serv_len_cnt];
                    dest_buffer[long_str_len+1] = src_buffer[serv_len_cnt+1];
                    long_str_len += 2;
                }
                serv_len_cnt += 2;
            }
            dest_buffer[long_str_len] = '\0';
            dest_buffer[long_str_len + 1] = '\0';
            long_str_len += 2;

            EPGE_DBG(("ENGAPIAppBaseGetLongString DVB_UNICODE_PRE long length[%d]",
                    long_str_len));
        }
        break;

        case DVB_8859_EXT_PRE:
        {
            dest_buffer[0] = src_buffer[0];
            dest_buffer[1] = src_buffer[1];
            dest_buffer[2] = src_buffer[2];

            long_str_len += 3;
            serv_len_cnt += 3;

            while ((serv_len_cnt < src_buffer_len) &&
                (src_buffer[serv_len_cnt] != '\0'))
            {
                if (src_buffer[serv_len_cnt] != 0x86 && src_buffer[serv_len_cnt] != 0x87)
                {
                    dest_buffer[long_str_len] = src_buffer[serv_len_cnt];
                    long_str_len += 1;
                }
                serv_len_cnt += 1;
            }
            dest_buffer[long_str_len] = '\0';
            long_str_len += 1;

            EPGE_DBG(("ENGAPIAppBaseGetLongString DVB_8859_EXT_PRE long length[%d]",
                    long_str_len));
        }
        break;

        default:
        case DVB_CYRILLIC_PRE:
        case DVB_ARABIC_PRE:
        case DVB_GREEK_PRE:
        case DVB_HEBREW_PRE:
        case NDS_REVERSED_HEBREW:
        case DVB_LATIN9_PRE:
        case DVB_LATIN5_PRE:
        {
            dest_buffer[long_str_len] = src_buffer[serv_len_cnt];
            ++long_str_len;
            ++serv_len_cnt;

            while ((serv_len_cnt < src_buffer_len) &&
                (src_buffer[serv_len_cnt] != '\0'))
            {
                if (src_buffer[serv_len_cnt] != 0x86 && src_buffer[serv_len_cnt] != 0x87)
                {
                    dest_buffer[long_str_len] = src_buffer[serv_len_cnt];
                    long_str_len += 1;
                }
                serv_len_cnt += 1;
            }
            dest_buffer[long_str_len] = '\0';
            long_str_len += 1;

            EPGE_DBG(("ENGAPIAppBaseGetLongString DVB_GENERAL long length[%d]",
                    long_str_len));
        }
    }

    *dest_buffer_len = long_str_len;

    EPGE_EXIT_DBG((" ENGAPIAppBaseGetLongString status = %d", status));
    return status;
}
#endif

/*Function to convert AR value into core exposed API AR (TV_ASPECT_RATIO)*/
STATUS ENGAPIAppBaseConvertAspectRatioToAPIAspectRatio(_in_ ASPECT_RATIOS core_aspect_ratio,
                                                       _out_ TV_ASPECT_RATIOS *api_aspect_ratio)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAppBaseConvertAspectRatioToAPIAspectRatio"));
    EPGE_DBG(("ENGAPIAppBaseConvertAspectRatioToAPIAspectRatio: Input: AR = %d", core_aspect_ratio));

    if (api_aspect_ratio != NULL)
    {
        if (AR16_9 == core_aspect_ratio)
        {
            *api_aspect_ratio = TV_16_9;
        }
        else if (AR4_3 == core_aspect_ratio)
        {
            *api_aspect_ratio = TV_4_3;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIAppBaseConvertAspectRatioToAPIAspectRatio:core AR value is not matched with API AR value"));
        }

        EPGE_DBG(("ENGAPIAppBaseConvertAspectRatioToAPIAspectRatio:TV Aspect Ratio: %d,status = %d",*api_aspect_ratio, status));
    }

    EPGE_EXIT_DBG(("ENGAPIAppBaseConvertAspectRatioToAPIAspectRatio:status[%d]", status));
    return status;
}

/* Function to get the DVB Event quadruplet from the passed string. */
STATUS ENGAPIAppBaseGetDvbQuadrupletFromString(_in_ UBYTE *prop_str, _in_out_ USHORT *onid,
    _in_out_ USHORT *tsid, _in_out_ USHORT *svcid, _in_out_ USHORT *evtid)
{
    STATUS status = ERROR;
    UBYTE *chr1 = NULL;
    UBYTE *chr2 = NULL;
    UBYTE str[5U] = "";
    ULONG str_len = 0U;
    ULONG network_id = 0;
    ULONG transport_stream_id = 0;
    ULONG service_id = 0;
    ULONG event_id = 0;

    EPGE_ENTRY_DBG(("ENGAPIAppBaseGetDvbQuadrupletFromString"));
    EPGE_DBG(("ENGAPIAppBaseGetDvbQuadrupletFromString: dvb_string: [%s]",
        prop_str));

    if ((prop_str == NULL) || (onid == NULL) || (tsid == NULL) || (svcid == NULL)
        || (evtid == NULL))
    {
        EPGE_DBG((" ENGAPIAppBaseGetDvbQuadrupletFromString: Invalid Parameters passed."));
        EPGE_EXIT_DBG((" ENGAPIAppBaseGetDvbQuadrupletFromString"));
        return ERROR;
    }

    /* DVB Event string is of type "dvb://onid.tsid.svcid.evtid".
       Extract "onid", "tsid", "svcid" and "evtid" from it */
    /* Get "onid" */
    if ((chr1 = (UBYTE *)strchr((const char *)prop_str, '/')) == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIAppBaseGetDvbQuadrupletFromString: Invalid string passed"));
    }
    else
    {
        chr1 += 2;
        if ((chr2 = (UBYTE *)strchr((char *)prop_str, '.')) == NULL)
        {
            EPGE_ERROR_DBG(("ENGAPIAppBaseGetDvbQuadrupletFromString: Invalid string passed"));
        }
        else
        {
            str_len = (ULONG)(strlen((char *)chr1) - strlen((char *)chr2));
            strncpy((char *)str, (char *)chr1, (size_t)str_len);
            str[str_len] = 0U;
            sscanf((const char *)str, (const char *)"%u", (unsigned int *)&network_id);

            /* Get "tsid" */
            chr1 = chr2 + 1;
            if ((chr2 = (UBYTE *)strchr((char *)chr1, '.')) == NULL)
            {
                EPGE_ERROR_DBG(("ENGAPIAppBaseGetDvbQuadrupletFromString: Invalid string passed"));
            }
            else
            {
                str_len = (ULONG)(strlen((char *)chr1) - strlen((char *)chr2));
                strncpy((char *)str, (char *)chr1, (size_t)str_len);
                str[str_len] = 0U;
                sscanf((const char *)str, (const char *)"%u", (unsigned int *)&transport_stream_id);

                /* Get "svcid" */
                chr1 = chr2 + 1;
                if ((chr2 = (UBYTE *)strchr((char *)chr1, '.')) == NULL)
                {
                    EPGE_ERROR_DBG(("ENGAPIAppBaseGetDvbQuadrupletFromString: Invalid string passed"));
                }
                else
                {
                    str_len = (ULONG)(strlen((char *)chr1) - strlen((char *)chr2));
                    strncpy((char *)str, (char *)chr1, (size_t)str_len);
                    str[str_len] = 0U;
                    sscanf((const char *)str, (const char *)"%u", (unsigned int *)&service_id);

                    /* Get "evtid" */
                    chr1 = chr2 + 1;
                    strcpy((char *)str, (char *)chr1);
                    sscanf((const char *)str, (const char *)"%u", (unsigned int *)&event_id);

                    status  = OK;
                }
            }
        }
    }


    if (status == OK)
    {
        *onid = (USHORT)network_id;
        *tsid = (USHORT)transport_stream_id;
        *svcid = (USHORT)service_id;
        *evtid = (USHORT)event_id;
    }

    EPGE_EXIT_DBG(("ENGAPIAppBaseGetDvbQuadrupletFromString"));
    return status;
}

STATUS ENGAPIAppBaseGetDvbServiceTripletFromServiceURI(_in_ UBYTE *service_uri,
	_in_out_ SERVICE_REF *service_ref)
{
    STATUS status  = ERROR;
    ULONG onid = 0;
    ULONG tsid = 0;
    ULONG svcid = 0;

    EPGE_ENTRY_DBG(("ENGAPIAppBaseGetDvbServiceTripletFromServiceURI"));

    if (service_uri != NULL && service_ref != NULL)
    {
        /* Extract service ref from the dvb triplet */
        /* Service ref format is "dvb://onid.tsid.sid." */
        sscanf((const char *)service_uri, "dvb://%x.%x.%x",
                        (unsigned int *)&onid, (unsigned int *)&tsid,
                        (unsigned int *)&svcid);
        EPGE_DBG(("network_id[%d], service_id[%d], tsid[%d]", onid,\
                                                         svcid, tsid));
        service_ref->original_network_id = (USHORT)onid;
        service_ref->transport_stream_id = (USHORT)tsid;
        service_ref->service_id = (USHORT)svcid;
        status = OK;
    }

    EPGE_DBG(("ENGAPIAppBaseGetDvbServiceTripletFromServiceURI status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIAppBaseGetDvbServiceTripletFromServiceURI"));
    return status;
}

STATUS ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet(
    _in_ SERVICE_REF *service_ref, _out_ UBYTE *service_uri)
{
    STATUS status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet"));

    if ((service_ref != NULL) && (service_uri != NULL))
    {
        /* create service uri from service ref */
        /* service uri format is "dvb://onid.tsid.sid." */
        sprintf((char *)service_uri, "dvb://%x.%x.%x", service_ref->original_network_id,
            service_ref->transport_stream_id, service_ref->service_id);

        EPGE_DBG(("ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet: service_uri[%s]", service_uri));
        status = OK;
    }

    EPGE_DBG(("ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet"));
    return status;
}

STATUS ENGAPIAppbaseAtoi(_in_ UBYTE* string, _out_ ULONG* number)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAppbaseAtoi"));

    if ((string != NULL) && (number != NULL))
    {
        status = APPBASE_Atoi(string,number);
    }
    EPGE_EXIT_DBG(("ENGAPIAppbaseAtoi:status[%d]", status));
    return status;
}

STATUS ENGAPIAppbaseGetCountryName(_in_ COUNTRY_CODE * dvb_country_code, _out_ UBYTE * country_name)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAppbaseGetCountryName "));

    if ((dvb_country_code != NULL) && (country_name != NULL))
    {
        status = CLIENT_GetCountryNameFromDVBCountryCode(dvb_country_code, country_name);
    }
    EPGE_EXIT_DBG(("ENGAPIAppbaseGetCountryName: status[%d]", status));
    return status;
}

STATUS ENGAPIAppbaseGetLocatorFromServiceReference(
    _in_ SERVICE_REF *serv_ref, _out_ LOCATOR *locator)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAppbaseGetLocatorFromServiceReference "));

    if ((serv_ref != NULL) && (locator != NULL))
    {
        status = APPBASE_GetLocatorFromServiceReference(serv_ref, locator);
    }
    EPGE_EXIT_DBG(("ENGAPIAppbaseGetLocatorFromServiceReference: status[%d]", status));

    return status;
}

#ifdef FEATURE_QR_ENCODING
/* API to Provide shuffle index to shuffle the QR code string*/
STATUS ENGAPIAppbaseGetShuffleIds(ULONG shuffle_id, ULONG string_len, ULONG* string_index_array)
{
    STATUS  status = OK;
    ULONG   itr = 0;
    ULONG   ret =0;

    EPGE_ENTRY_DBG(("ENGAPIAppbaseGetShuffleIds "));

    EPGE_DBG(("ENGAPIAppbaseGetShuffleIds: shuffle_id[%d] string_len[%d]", shuffle_id, string_len));

    if (NULL == string_index_array)
    {
        status = ERROR;
        EPGE_ERROR_DBG(("ENGAPIAppbaseGetShuffleIds() <string_index_array not VALID buffer>"));
        return status;
    }

    for (itr = 0; itr < string_len; itr++)
    {
        ret = MillerShuffleAlgo_a(itr, shuffle_id, string_len);
        if (ret > string_len)
        {
            status = ERROR;
            break;
        }
        else
        {
            string_index_array[itr] = ret;
        }
    }

#ifdef QRCODE_ENCODING_DEBUG
    EPGE_DBG(("\nENGAPIAppbaseGetShuffleIds(): Shuffle index list:\n"));
    for (itr = 0; itr < string_len; itr++)
    {
        EPGE_DBG(("%d  ", string_index_array[itr]));
    }
    EPGE_DBG(("\n"));
#endif

    EPGE_EXIT_DBG(("ENGAPIAppbaseGetShuffleIds: status[%d]", status));
    return status;
}
#endif

/****************Functions Internal To AppEngine ******************************/
/* ST compiler does not support itoa() function */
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
        EPGE_DBG((" APPBASE_Itoa _in_ number[%d] _in_ base[%d] _out_ buf[%s]",number,base,buf));
        return status;
    }

/* ST compiler does not support atoi() function */
STATUS
    APPBASE_Atoi(_in_ UBYTE* string, _out_ ULONG* number)
    {
        STATUS              status          = ERROR             ;
        SHORT               negive_flag     = 1                 ;
        USHORT              count           = 0                 ;

        EPGE_ENTRY_DBG(("APPBASE_Atoi "));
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

        EPGE_DBG((" APPBASE_Atoi _in_ string[%s] _out_ number[%d]",string,*number));
        return status;
    }


LONG
    APPBASE_TimeDiff(_in_ NDS_TIME time1, _in_ NDS_TIME time2)
    {
        LONG            difference          = 0             ;
        ULONG           time_ansi_1         = 0             ;
        ULONG           time_ansi_2         = 0             ;
        STATUS          status              = ERROR  ;

        status = APINdsTimeToAnsiTimeType(&time1, &time_ansi_1);
        EPGE_DBG(("APPBASE_TimeDiff [APINdsTimeToAnsiTimeType status = %d] ",status));

        status = APINdsTimeToAnsiTimeType(&time2, &time_ansi_2);
        EPGE_DBG(("APPBASE_TimeDiff[APINdsTimeToAnsiTimeType status = %d]",status));

        /*  calculation of difference done in two steps to force conversion from */
        /*  unsigned to signed */

        difference = (LONG)time_ansi_1 - (LONG)time_ansi_2;

        EPGE_DBG(("APPBASE_TimeDiff[difference= %d] ",difference));

        return difference;

    }

/*-----------------------------------------------------------------------------
 APPBASE_AddTime: inputs a time date structure, & a number of seconds, & returns
 a time date structure of the two added together
-----------------------------------------------------------------------------*/
NDS_TIME
     APPBASE_AddTime(NDS_TIME date_time, LONG secs)
    {
        NDS_TIME    nds_date_time;
        STATUS      status = ERROR;
        nds_date_time.mjd = date_time.mjd;
        nds_date_time.mutc = date_time.mutc;
        status=APIAddSecondsToNdsTime(&nds_date_time, secs);
        EPGE_DBG(("APPBASE_TimeDiff[APIAddSecondsToNdsTime status= %d] ",status));
        return(nds_date_time);
    }

STATUS
    APPBASE_ConvertAnsiTimeToLocalAnsiTM(_in_ ULONG ansi_time, _out_ ANSI_TIME  *ansi_tm)
    {
        STATUS          status          = ERROR         ;
        NDS_TIME        nds_time        = {0}           ;

        status = APIAnsiTimeTypeToNdsTime(&ansi_time, &nds_time);
        EPGE_DBG(("APPBASE_ConvertAnsiTimeToLocalAnsiTM[APIAnsiTimeTypeToNdsTime status = %d] ",status));

        status = APIConvertUtcTimeToLocalTime(&nds_time);
        EPGE_DBG(("APPBASE_ConvertAnsiTimeToLocalAnsiTM[APIConvertUtcTimeToLocalTime status = %d] ",status));

        status = APIConvertNdsTimeToAnsiTime(&nds_time,(struct tm *) ansi_tm);
        EPGE_DBG(("APPBASE_ConvertAnsiTimeToLocalAnsiTM[APIConvertNdsTimeToAnsiTime status = %d] ",status));

        return status;
    }

void
    APPENGINE_DebugMessageString(_in_ const char *msg)
    {
        #if defined (_DEBUG)
            #ifndef WIN32
                InteractiveSendRs232Info((UBYTE *)msg);
            #endif
        #endif /*DEBUG*/

        #if defined (WIN32)
            {
                extern void PrintErrorLine (const char*);
                PrintErrorLine(msg);
            }
        #endif
    }

void
    APPENGINE_DebugMessage(_in_ const char *msg, ...)
    {
        static char debug_str[512]  = { 0 };
        va_list     args;

        debug_str[0] = '\0';
        va_start (args, msg);
        vsprintf ((char *)debug_str, msg, args);
        va_end(args);

        APPENGINE_DebugMessageString(debug_str);
    }

void
    APPENGINE_FeatureDebugHeader (ULONG  severityFlags, const UBYTE compId, const char* fileName, const char* funcName, ULONG nLine)
    {
        char * file_name    = NULL;

        file_name  = parse_fileName(fileName);
        APIStrnCpy((UBYTE *)f_file_name, (const UBYTE *)file_name, MAX_FILE_NAME_SIZE);
        APIStrnCpy((UBYTE *)f_func_name, (const UBYTE *)funcName, MAX_FUNC_NAME_SIZE);
        f_line_no           = nLine;
        f_comp_id           = compId;
        f_severity_flags    = severityFlags;
    }

void
    APPENGINE_FeatureDebugMessage(const char *msg, ...)
    {
        char print_buffer[MAX_DEBUG_MSG_SIZE];
        va_list argptr;

        /* message */
        va_start(argptr, msg);
        vsprintf(print_buffer, msg, argptr);
        va_end(argptr);

        APIDebug(f_comp_id,f_file_name,f_func_name,f_line_no,f_severity_flags,(const char *)print_buffer);
    }

/* Event Compare between two DVB_EVENT_REF */
BOOLEAN
    APPBASE_CompareDVBEventRef(_in_ DVB_EVENT_REF *first_evt_ref, _in_ DVB_EVENT_REF *second_ev_ref)
    {
        BOOLEAN                 ret                     = FALSE         ;

        if( (first_evt_ref->original_network_id == second_ev_ref->original_network_id)  &&
            (first_evt_ref->transport_stream_id == second_ev_ref->transport_stream_id)  &&
            (first_evt_ref->service_id == second_ev_ref->service_id)                    &&
            (first_evt_ref->event_id == second_ev_ref->event_id))
        {
            ret = TRUE;
        }

        return ret;
    }

BOOLEAN APPBASE_CompareDVBEventInfo(_in_ void *first_evt_info, _in_ void *second_evt_info)
{
    BOOLEAN ret = FALSE;
    DVB_EVENT_INFO *first_dvb_evt_info = NULL;
    DVB_EVENT_INFO *second_dvb_evt_info = NULL;

    if (NULL != first_evt_info && NULL != second_evt_info)
    {
        first_dvb_evt_info = (DVB_EVENT_INFO *)first_evt_info;
        second_dvb_evt_info = (DVB_EVENT_INFO *)second_evt_info;

        ret = APPBASE_CompareDVBEventRef(&first_dvb_evt_info->evt_ref,
                        &second_dvb_evt_info->evt_ref);
        if (TRUE == ret)
        {
            if (first_dvb_evt_info->evt_content != second_dvb_evt_info->evt_content ||
                first_dvb_evt_info->evt_rating != second_dvb_evt_info->evt_rating ||
                first_dvb_evt_info->evt_genre != second_dvb_evt_info->evt_genre ||
                first_dvb_evt_info->evt_start_day != second_dvb_evt_info->evt_start_day ||
                first_dvb_evt_info->evt_start_time != second_dvb_evt_info->evt_start_time ||
                first_dvb_evt_info->evt_duration != second_dvb_evt_info->evt_duration)
            {
                ret = FALSE;
            }
        }
    }

    return ret;
}

/* Service compare between two SERVICE_REF */
BOOLEAN
    APPBASE_CompareDVBServiceRef(_in_ SERVICE_REF *first_srv_ref, _in_ SERVICE_REF *second_srv_ref)
    {
        BOOLEAN                 ret                     = FALSE         ;

        if((first_srv_ref->original_network_id == second_srv_ref->original_network_id)  &&
            (first_srv_ref->transport_stream_id == second_srv_ref->transport_stream_id) &&
            (first_srv_ref->service_id == second_srv_ref->service_id))
        {
            ret = TRUE;
        }

        return ret;
    }

/* RD:The separate CQ Needs to raise to remove the below duplicate Function
   END :-( */
void APPBASE_ChangeEndianLong( _in_out_ ULONG * data , _in_ UBYTE num_bytes)
{
    LPS_API_UTIL_ChangeEndianLong(data,num_bytes);
}

void APPBASE_ChangeEndianShort(_in_out_ USHORT * data)
{
    LPS_API_UTIL_ChangeEndianShort(data);
}

void
    APPBASE_YMDToModJulienDate ( _out_ USHORT *local_mjd, _in_ USHORT year, _in_ UBYTE month, _in_ UBYTE day )
{
    LPS_API_UTIL_YMDToModJulienDate(local_mjd,year,month,day);
}

/* Determine whether time from core is available */
BOOLEAN
    APPBASE_IsSystemTimeAvailable(void)
    {
        STATUS      status      = ERROR;
        NDS_TIME    nds_time    = {0};
        static BOOLEAN      available   = FALSE;

        /* ULive00885851 : Core api need not be called for every time. Once the system time is available
           further request for system time is going to be true always*/
        if (available == FALSE)
        {
        status = APIGetUtcNdsCurrentTime(&nds_time);
        EPGE_DBG(("APPBASE_ConvertAnsiTimeToLocalAnsiTM[APIGetUtcNdsCurrentTime status = %d] ",status));
        if(status == OK)
        {
            available = TRUE;
        }
        }

        return available;
    }

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
STATUS APPBASE_UpdateContentIdentifier(_in_out_ LOCATOR* loc)
{
    if (loc->content_identifier[0] == '\0')
    {
        return APPBASE_GetContentIdentifierFromLocator(loc, loc->content_identifier);
    }
    else
    {
        return OK;
    }
}

STATUS APPBASE_GetContentIdentifierFromLocator(_in_ LOCATOR* loc, _out_ UBYTE* content_identifier)
{
    /* To avoid implementation duplication in LPS & AppEngine, LPS uil api called from here
     * But it is not LPS responsibility to operate on Content Utils
     * This util functions should be taken in common place where AppEngine & LPS can access
     */
    return LPS_API_UTIL_GetContentIdentifierFromLocator(loc,  content_identifier);
}

STATUS APPBASE_GetContentIdentifierFromProgramId(_in_ ULONG xtv_program_id, _out_ UBYTE *content_identifier)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};

    if ((NULL != content_identifier) && (XPROGRAM_ID_ILLEGAL != xtv_program_id))
    {
        locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        locator.loc.xtv_prog_id = xtv_program_id;
        status = APPBASE_GetContentIdentifierFromLocator(&locator, content_identifier);
        EPGE_DBG(("APPBASE_GetContentIdentifierFromLocator() <return status = %d>", status));
    }
    else
    {
        EPGE_DBG(("APPBASE_GetContentIdentifierFromLocator() <Invalid Input>"));
    }

    EPGE_DBG(("APPBASE_GetContentIdentifierFromProgramId() <return status = %d>", status));
    return status;
}

STATUS APPBASE_GetContentIDFromCU(_in_ UBYTE* content_identifier, _in_out_ UBYTE *content_id, _in_ UBYTE buffer_length)
{
    STATUS status = ERROR;

    if ((NULL != content_identifier) && (NULL != content_id))
    {
        status = CU_GetContentReference(content_identifier,
                      CU_GET_REF_TYPE_CONTENT_ID, content_id, buffer_length);
    }

    EPGE_DBG(("APPBASE_GetContentIDFromCU() <return status = %d>", status));

    return status;
}

STATUS APPBASE_GetContentInstanceIDFromCU(_in_ UBYTE* content_identifier, _in_out_ UBYTE *content_inst_id, _in_ UBYTE buffer_length)
{
    STATUS status = ERROR;

    if ((NULL != content_identifier) && (NULL != content_inst_id))
    {
        status = CU_GetContentReference(content_identifier,
                      CU_GET_REF_TYPE_CONTENT_INST_ID,
                      content_inst_id,
                      buffer_length);
    }

    EPGE_DBG(("APPBASE_GetContentInstanceIDFromCU() <return status = %d>", status));

    return status;
}

STATUS APPBASE_GetUdnFromCU(_in_ UBYTE *content_identifier, _in_ UBYTE buffer_length, _out_ UBYTE *udn)
{
    STATUS status = ERROR;

    if ((NULL != content_identifier) && (NULL != udn))
    {
        status = CU_GetContentReference(content_identifier,
                      CU_GET_REF_TYPE_UDN,
                      udn,
                      buffer_length);
    }

    EPGE_DBG(("APPBASE_GetUdnFromCU() <return status = %d>", status));

    return status;
}

STATUS APPBASE_GetUPIDFromCU(_in_ UBYTE* content_identifier, _out_ ULONG* upid)
{
    STATUS status = ERROR;
    UBYTE other_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    LOCATOR_TYPE loc_type = LOCATOR_TYPE_UNKNOWN;

    if ((NULL == content_identifier) || (NULL == upid))
    {
        EPGE_DBG(("APPBASE_GetUPIDFromCU() <NULL input param>"));
        return ERROR;
    }
    status = APPBASE_GetLocatorTypeFromCU(content_identifier, &loc_type);
    EPGE_DBG(("APPBASE_GetUPIDFromCU() <loc Type = %d return status = %d>", loc_type, status));

    if ((OK == status) && (LOCATOR_TYPE_LINK_EVENT == loc_type))
    {
        status = CU_GetContentReference(content_identifier,
                               CU_GET_REF_TYPE_OTHER_IDENTIFIER,
                               other_identifier,
                               MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if (OK == status)
        {
            status = DecodeIntDataFromBuffer(other_identifier, CONTENT_OTHER_ID_UPID_PREFIX, upid);
        }

        EPGE_DBG(("APPBASE_GetUPIDFromCU():CU_GetContentReference <return status = %d>", status));
    }
    else
    {
        status = ERROR;
        EPGE_DBG(("APPBASE_GetUPIDFromCU():status = %d>", status));
    }
    EPGE_DBG(("APPBASE_GetLocatorFromCU() <return status = %d>", status));

    return status;
}

STATUS APPBASE_GetLocatorFromCU(_in_ UBYTE* content_identifier, _out_ LOCATOR* loc)
{
    /* To avoid implementation duplication in LPS & AppEngine, LPS uil api called from here
     * But it is not LPS responsibility to operate on Content Utils
     * This util functions should be taken in common place where AppEngine & LPS can access
     */
    return LPS_API_UTIL_GetLocatorFromCU(content_identifier, loc);
}

STATUS APPBASE_GetOriginTypeFromCU(_in_ UBYTE* content_identifier, _out_ CONTENT_ORIGIN_TYPE *origin_type)
{
    /* To avoid implementation duplication in LPS & AppEngine, LPS uil api called from here
     * But it is not LPS responsibility to operate on Content Utils
     * This util functions should be taken in common place where AppEngine & LPS can access
     */
    return LPS_API_UTIL_GetOriginTypeFromCU(content_identifier, origin_type);
}

STATUS APPBASE_GetLocatorTypeFromCU(_in_ UBYTE* content_identifier, _out_ LOCATOR_TYPE *loc_type)
{
    /* To avoid implementation duplication in LPS & AppEngine, LPS uil api called from here
     * But it is not LPS responsibility to operate on Content Utils
     * This util functions should be taken in common place where AppEngine & LPS can access
     */
    return LPS_API_UTIL_GetLocatorTypeFromCU(content_identifier, loc_type);
}

STATUS ENGAPIAppBaseGetContentIdentifierFromLocatorParam(_in_ LOCATOR_CREATION_PARAM * loc_creation_param, _out_ UBYTE* content_identifier)
{
    STATUS status = OK;
    void *content_data = NULL;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_INVALID;
    CU_CONTENT_REFERENCE content_ref = {0};

    if ((NULL == loc_creation_param) || (NULL == content_identifier))
    {
        EPGE_ERROR_DBG(("ENGAPIAppBaseGetContentIdentifierFromLocatorParam() <NULL input param>"));
        return ERROR;
    }

    EPGE_DBG(("ENGAPIAppBaseGetContentIdentifierFromLocatorParam() <loc_type = %d> <origin_type = %d>",
        loc_creation_param->loc_type, loc_creation_param->origin_type));

    switch (loc_creation_param->loc_type)
    {
        case LOCATOR_TYPE_DVB_EVENT:
        case LOCATOR_TYPE_DVB_REF_EVENT:
        case LOCATOR_TYPE_DVB_TS_EVENT:
        {
            content_type = CU_CONTENT_TYPE_LINEAR;
            content_ref.content_id = loc_creation_param->content_id;
            content_ref.content_instance_id = loc_creation_param->content_instance_id;
            content_data = &content_ref;
        }
        break;

        case LOCATOR_TYPE_IP_EVENT:
        {
            content_type = CU_CONTENT_TYPE_VOD;
            content_ref.content_id = loc_creation_param->content_id;
            content_ref.content_instance_id = loc_creation_param->content_instance_id;
            content_data = &content_ref;
        }
        break;

        /* For Link event, UPID will be provided for which content
           identifier has to be returned. */
        case LOCATOR_TYPE_LINK_EVENT:
        {
            content_type = CU_CONTENT_TYPE_LINK;
            content_ref.content_id = loc_creation_param->content_id;
            content_ref.content_instance_id = loc_creation_param->content_instance_id;
            content_ref.other_identifier = (void *)loc_creation_param->other_identifier;
            content_data = &content_ref;
        }
        break;

        /* Not supported for these locators */
        case LOCATOR_TYPE_DVB_SERVICE:
        case LOCATOR_TYPE_XTV_EVENT:
        case LOCATOR_TYPE_GROUP_CONTENT:
        default:
            EPGE_DBG(("ENGAPIAppBaseGetContentIdentifierFromLocatorParam() <loc_type not supported>"));
            status = ERROR;
        break;
    }

    if(loc_creation_param->origin_type != ORIGIN_TYPE_REMOTE_NETWORK)
    {
        EPGE_DBG(("ENGAPIAppBaseGetContentIdentifierFromLocatorParam() <origin_type not supported>"));
        status = ERROR;
    }
    ConvertEngOriginTypeToCUSource(loc_creation_param->origin_type, &content_source);

    if (OK == status)
    {
        status = CU_CreateContentIdentifier(content_source,
                        content_type, content_data, content_identifier,
                        EPGE_MAX_LOCATOR_URI_LENGTH);
        EPGE_DBG(("ENGAPIAppBaseGetContentIdentifierFromLocatorParam()"
            "<CU_CreateContentIdentifier status = %d content_identifier = %s>",
            status, content_identifier));
    }
    EPGE_DBG(("ENGAPIAppBaseGetContentIdentifierFromLocatorParam() <return status = %d>", status));

    return status;
}

STATUS APPBASE_CreateXTVEventLocatorForHomeNetwork(_in_ ULONG xtv_prog_id, _in_ UBYTE *udn, _out_ LOCATOR *xtv_loc)
{
    STATUS                  status = ERROR;
    UBYTE                   udn_buffer[MAX_UDN_LEN] = {0};
    UBYTE                   object_id[MAX_OBJECT_ID_STR_LEN] = {0};
    CU_MRDVR_CONTENT_REF    content_ref = {0};

    if ((xtv_prog_id == 0) || (NULL == udn) || ('\0' == udn[0]) || (NULL == xtv_loc))
    {
        EPGE_DBG(("APPBASE_CreateXTVEventLocatorForHomeNetwork: invalid Input"));
        return status;
    }

    xtv_loc->loc_type        = LOCATOR_TYPE_XTV_EVENT;
    xtv_loc->origin_type     = ORIGIN_TYPE_HOME_NETWORK;
    xtv_loc->loc.xtv_prog_id = xtv_prog_id;

    /* Form UDN value */
    content_ref.udn = udn_buffer;
    APIStrnCpy((UBYTE *)content_ref.udn, udn, MAX_UDN_LEN);

    /* Form XTV program ID in Home network locator format */
    content_ref.group_content_id = object_id;
    snprintf((char *)content_ref.group_content_id,
             MAX_OBJECT_ID_STR_LEN,
             PROG_ID_PREFIX"%lu",
             xtv_loc->loc.xtv_prog_id);

    status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_MRDVR,
                               CU_CONTENT_TYPE_PVR,
                               &content_ref,
                               xtv_loc->content_identifier,
                               EPGE_MAX_LOCATOR_URI_LENGTH);
    EPGE_DBG(("APPBASE_CreateXTVEventLocatorForHomeNetwork: CU_CreateContentIdentifier: "
                   "status[%d] udn[%s] content_identifier[%s]",
                   status, content_ref.udn, xtv_loc->content_identifier));

    return status;
}

#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

STATUS APPBASE_HandlePassiveStandby(_in_ OPERATING_MODES mode)
{
    STATUS status = OK;

    if (SHUTDOWN_MODE == mode)
    {
        ClearAllSecondTimers();
        status = ClearAllMiliSecondTimers();
    }
    else if(STANDBY_MODE == mode)
    {
        /* No action required */
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TIMEUTIL_SetTimer
 *  Description   : Engine Api to set the Timer . If the same timer is used ,
 *                   old timer will be replaced by the new one .
 *
 *  Parameters    : timer : The timer to set
 *  Returns       : OK, ERROR
 *
 ******************************************************************************/
STATUS TIMEUTIL_SetTimer(TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;
    UBYTE timer_index = 0;

    if (!timer || !timer->timer_proc)
    {
        EPGE_ERROR_DBG(("TIMEUTIL_SetTimer timer pointer is NULL"));
        return status;
    }
    /*  if this timer is currently set,use it */
    for ( ; timer_index < NUMTIMERS; timer_index++)
    {
        if (f_timers[timer_index] == timer)
        {
            break;
        }
    }

    /*  if not,just find an empty timer slot */
    if (timer_index >= NUMTIMERS)
    {
        timer_index = f_previous;
        do
        {
            timer_index = ( timer_index + 1 ) % NUMTIMERS;
            if (f_timers[timer_index] == NULL)
            {
                /* ULive00885851 : The 'f_time_from_bootup' has to be updated with the system time
                   before setting any timer*/
                UpdateTimeFromBootup();
                timer->delay += f_time_from_bootup;
                f_timers[timer_index] = timer;
                f_previous = timer_index;
                status = OK;
            }
        } while(timer_index != f_previous);
    }
    else
    {
        timer->delay += f_time_from_bootup;
        f_timers[timer_index] = timer;
        status = OK;
    }

    if (status == ERROR)
    {
        EPGE_FATAL_DBG((" Set timer Failed!!!"));
    }
    EPGE_DBG(("TIMEUTIL_SetTimer[status = %d ] ",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : TIMEUTIL_ClearTimer
 *  Description   : The timer to clear
 *
 *  Parameters    : timer :
 *  Changes       : f_timers
 *  Returns       : OK, ERROR
 *
 ******************************************************************************/
STATUS TIMEUTIL_ClearTimer(TIMEUTIL_TIMER *timer)
{
    UBYTE timer_index = 0;
    STATUS status = ERROR;

    for ( ; timer_index < NUMTIMERS; timer_index++)
    {
        if (f_timers[timer_index] == timer)
        {
            f_timers[timer_index] = NULL;
            status = OK;
            break;
        }
    }
    EPGE_DBG((" TIMEUTIL_ClearTimer[status = %d ]",status));
    return status;
}

BOOLEAN TIMEUTIL_IsTimerRunning(TIMEUTIL_TIMER *timer)
{
    UBYTE timer_index = 0;
    BOOLEAN is_running = FALSE;

    for ( ; timer_index < NUMTIMERS; timer_index++)
    {
        if (f_timers[timer_index] == timer)
        {
            is_running = TRUE;
            break;
        }
    }
    EPGE_DBG((" TIMEUTIL_IsTimerRunning[is_running = %d ]", is_running));
    return is_running;
}
/****************************************************************************************/
/*                                                                                      */
/*  Function Name : TIMEUTIL_SecondHandler                                              */
/*  Description   : Called on every EV_TICK_SECOND .Timer should be expired after nth   */
/*                  secs ,not on  nth secs                                              */
/*                                                                                      */
/*  Parameters    : NONE                                                                */
/*  Returns       : STATUS from timer callback, or OK if no callback called.            */
/*                                                                                      */
/****************************************************************************************/
STATUS TIMEUTIL_SecondHandler(ULONG event, void *payload)
{
    UBYTE timer_index = 0;
    LONG diff_time      = 0;
    TIMEUTIL_TIMER *nexttimer = NULL;

    diff_time = UpdateTimeFromBootup();
    if (diff_time)
    {
        for ( ; timer_index < NUMTIMERS; timer_index++)
        {
            nexttimer = f_timers[timer_index];
            if (nexttimer != NULL)
            {
                if (nexttimer->delay <= f_time_from_bootup)
                {
                    /* The timer_proc may reset the timer,so first clear it */
                    f_timers[timer_index] = NULL;
                    nexttimer->timer_proc(nexttimer);
                 }
             }
         }
        secondCount += diff_time;
        if (secondCount/END_OF_DAY == 1)
        {
            secondCount = 0;
            dayCount++;
        }

/* If PPM support is not avaiable, we need to update second handle in LPS from
   appenine & notify reminders. If PPM support is available, this will happen
   from PPM context. */
#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
        XTVEIM_SecondHandler();
#endif

#ifdef FEATURE_PERIODIC_REBOOT
      PeriodicReboot_Handler(f_time_from_bootup);
#endif

    }
    return STATUS_CONTINUE;
}

void
    TIMEUTIL_GetUtcNdsCurrentTime(NDS_TIME *nds_time)
    {

        STATUS status = ERROR;
        status = APIGetUtcNdsCurrentTime(nds_time);
        EPGE_DBG(("TIMEUTIL_GetUtcNdsCurrentTime[APIGetUtcNdsCurrentTime status= %d] ",status));
        if (status != OK)
        {
            nds_time->mjd  = dayCount;
            nds_time->mutc = secondCount;
        }
    }

/* Call back function for the event EV_TIMER_EXPIRED. This is   */
/* called  when the timer set in milliseconds is expired        */
STATUS TIMERUTIL_Handler(ULONG event, void *payload)
{
    TIMER_NODE  *current    = f_timerlist_head;
    TIMER_NODE  *prev       = f_timerlist_head;

    AP_EV_TIMER_PAYLOAD *pl_timerid = NULL;

    pl_timerid = (AP_EV_TIMER_PAYLOAD *)payload;

    while (current != NULL)
    {
        if (current->timer_id == pl_timerid->timer_id)
        {
            if (current->timer_proc != NULL)
            {
                proc_callback.is_timer_proc_called = TRUE;
                proc_callback.timer_id = pl_timerid->timer_id;
                current->timer_proc(pl_timerid->user_data);

                proc_callback.is_timer_proc_called = FALSE;
                proc_callback.timer_id = INVALID_TIMER_ID;
            }

            if (current == f_timerlist_head)
            {
                f_timerlist_head = f_timerlist_head->next;
            }
            else
            {
                /*
                *  This is to handle scenario like, if new timer has added to
                *  f_timerlist_head in the context of current->timer_proc(); then
                *  f_timerlist_head will point to the last new node added. So we
                *  need to progress the previous pointer to the correct place.
                */
                for (prev = f_timerlist_head; (prev->next != current);
                    prev = prev->next);
                prev->next = current->next;
            }
            APIFree(current);
            break;
        }

        prev = current;
        current = current->next;
    }

    return OK;
}


/* Function to start the timer in milliseconds */
STATUS
    TIMERUTIL_StartTimer(_out_ ULONG *timer_id, _in_ ULONG delay,
        _in_ TIMER_CALLBACK timer_callback,_in_ TAG user_data)
    {
        STATUS      status          = ERROR;
        ULONG       timer_id_temp   = 0;
        TIMER_NODE  *temp             = NULL;

        status = APISetTimerCallback(delay,
                                     user_data,
                                     TIMERUTIL_Callback,
                                     &timer_id_temp);
        EPGE_DBG(("TIMERUTIL_StartTimer[APISetTimerCallback status =%d timer_id = %d]",status,timer_id_temp));
        if(status == OK)
        {
            temp = (TIMER_NODE*)APIMalloc(sizeof(TIMER_NODE));
            if(temp != NULL)
            {
               *timer_id = timer_id_temp;
                temp->timer_id = timer_id_temp;
                temp->timer_proc = timer_callback;
                temp->user_data = user_data;
                temp->next = f_timerlist_head;
                f_timerlist_head = temp;
            }
            else
            {
                APIClearTimerCallback(timer_id_temp);
                EPGE_DBG(("TIMERUTIL_StartTimer[APIMalloc failed]" ));
                status = ERROR;
            }
        }

        return status;
    }

/* Function to return the EPG stored payload for particular timer id */
STATUS
    TIMERUTIL_GetUserData(_in_ ULONG timer_id,_out_ TAG *user_data)
{
    STATUS      status      = ERROR;
    TIMER_NODE  *current    = f_timerlist_head;

    while (current != NULL)
    {
        if (current->timer_id == timer_id)
        {
            if(current->user_data != NULL)
            {
                *user_data = current->user_data;
                status = OK;
            }
        }
        current = current->next;
    }

    return status;
}


/* Function to clear the timer before it expires
   NOTE: It is not necessary to clear the timer after Expiry */
STATUS
    TIMERUTIL_StopTimer(ULONG timer_id)
{
    STATUS          status  = ERROR;
    TIMER_NODE      *temp   = f_timerlist_head;
    TIMER_NODE      *prev   = f_timerlist_head;

    EPGE_DBG(("TIMERUTIL_StopTimer[_in_ timer_id = %d ]",timer_id));

    if (!proc_callback.is_timer_proc_called || proc_callback.timer_id != timer_id)
    {
        while(temp!= NULL)
        {
            if(temp->timer_id == timer_id)
            {
                if (temp == f_timerlist_head)
                {
                    f_timerlist_head = f_timerlist_head->next;
                    prev = f_timerlist_head;
                }
                else
                {
                    prev->next = temp->next;
                }
                status = APIClearTimerCallback(timer_id);
                EPGE_DBG(("TIMERUTIL_StopTimer[APIClearTimer status = %d]",status));
                APIFree(temp);
                break;
            }

            prev = temp;
            temp = temp->next;
        }
    }
    else
    {
        EPGE_DBG(("StopTimer is not being executed  timer_id = %d "
            "is_timer_proc_called = %d", timer_id, proc_callback.is_timer_proc_called));
    }
    return status;
}

/*********************************************************************/
/* Function: APPBASE_ConvertBCDtoDecimal                                         */
/*                                                                   */
/* Description:  Convert BCD value to Decimal                                */
/*                                                                   */
/* Returns:                                                          */
/*      returns the converted value.                                 */
/*                                                                   */
/*********************************************************************/
ULONG APPBASE_ConvertBCDtoDecimal(ULONG BCD_value)
{
    return LPS_API_UTIL_ConvertBCDtoDecimal(BCD_value);
}

ULONG
    APPBASE_ConvertDecimalToBCD(ULONG value)
    {
        const ULONG power_table_2[MAX_ELEMENTS_POWER_TABLE] = {0x1000000, 0x100000, 0x10000,
                                       0x1000, 0x100, 0x10, 0x1};
        USHORT  digit_no    = 0;
        UBYTE   digit       = 0;
        USHORT  power_count = 0;
        BYTE    valuebuf[8] = {0};
        ULONG   ret_value   = 0;
        USHORT  buf_len     = 0;

        snprintf((char*)valuebuf,sizeof(valuebuf),"%ld", value);
        buf_len = strlen((char*)valuebuf);

        for (digit_no = 0; digit_no < buf_len; digit_no++)
        {
            digit = (UBYTE)(valuebuf[digit_no] - '0');
            power_count = (USHORT)(MAX_ELEMENTS_POWER_TABLE - buf_len + digit_no);

            if (power_count < MAX_ELEMENTS_POWER_TABLE )
            {
                ret_value += (power_table_2[power_count] * (ULONG)digit);
            }
        }
        EPGE_DBG(("APPBASE_ConvertDecimalToBCD[_in_ value =%d _out _ret_value = %d ]",value,ret_value ));
        return(ret_value);
    }

ULONG
    APPBASE_ConvertBinaryToBCD( ULONG value )
    {
        ULONG res = 0;
        UBYTE temp = 0;

        while( value != 0 )
        {
            res = res |((((( value % 100 ) / 10 ) * 16 ) + (( value % 100 ) % 10 )) << temp);
            value /= 100;
            temp += 8;
        }

        return res;
    }

USHORT
    APPBASE_RetrieveShortFromBytes(UBYTE *buffer, USHORT *bits_processed)
    {
        USHORT outval = 0;

        if(buffer != NULL && bits_processed != NULL)
        {
            outval = (USHORT)((buffer[(bits_processed[0] >> 3)] * 256)
                        + buffer[(bits_processed[0] >> 3) + 1]);
            bits_processed[0] += 16;
        }
        else
        {
            EPGE_DBG(("APPBASE_RetrieveShortFromBytes[NULL POINTER PASSED]"));
        }

        EPGE_DBG(("APPBASE_RetrieveShortFromBytes[outval = %d]", outval ));

        return (outval);
    }

/* Function to check whether the event with given Start Time & duration is expired. */
BOOLEAN
    APPBASE_IsEventExpired(_in_ NDS_TIME *event_start_time, _in_ ULONG event_duration)
    {
        BOOLEAN is_event_expired = FALSE;
        NDS_TIME current_time = {0};
        NDS_TIME event_end_time = {0};
        LONG diff_in_sec = 0;

        EPGE_ENTRY_DBG(("APPBASE_IsEventExpired()"));

        event_end_time = *event_start_time;
        APIAddSecondsToNdsTime(&event_end_time, event_duration);

        TIMEUTIL_GetUtcNdsCurrentTime(&current_time);

        diff_in_sec = APPBASE_TimeDiff(current_time, event_end_time);

        if(diff_in_sec > 0 )
        {
            is_event_expired = TRUE;
        }

        EPGE_DBG(("APPBASE_IsEventExpired(): Event End Time is [%d, %ld] (mjd, mutc) and Current Time is [%d, %ld] (mjd, mutc).  is_event_expired [%d]",
           event_end_time.mjd, event_end_time.mutc, current_time.mjd, current_time.mutc, is_event_expired));

        return is_event_expired;
    }


/* Convert BCD Date (YYYYMMDD) format to MJD Format */
STATUS APPBASE_ConvertBCDDatetoMJDFormat(_in_out_ ULONG *date)
{
    STATUS  status      = ERROR;
    NDS_TIME  nds_time  = {0};
    ANSI_TIME ansi_time = {0};

    ansi_time.tm_mday = APPBASE_ConvertBCDtoDecimal(*date&0x000000FF);
    ansi_time.tm_mon = APPBASE_ConvertBCDtoDecimal((*date&0x0000FF00)>>8);
    ansi_time.tm_year = APPBASE_ConvertBCDtoDecimal((*date&0xFFFF0000)>>16);
    status = APIConvertAnsiTimeToNdsTime(&ansi_time, &nds_time);
    if(status == OK)
    {
        *date = nds_time.mjd;
    }
    else
    {
        EPGE_DBG(("APPBASE_ConvertBCDDatetoMJDFormat[APIConvertAnsiTimeToNdsTime status = %d]", status ));
    }

    return status;
}

STATUS
    APPBASE_GetSourceLocatorFromServiceRef(_in_ SERVICE_REF* service, _out_  XLOCATOR* pSource_locator,
                                    _in_ BOOLEAN valid_eventid)
    {

        STATUS              status          = OK;
        XLOCATOR_EVENT      event_locator   = {0};
        LOCATOR             current_event   = {0};

        EPGE_ENTRY_DBG(("APPBASE_GetSourceLocatorFromServiceRef()"));

        memset(pSource_locator, 0, sizeof(XLOCATOR));

        if(valid_eventid == TRUE)
        {
            current_event.loc.srv_ref.service_id             = service->service_id;
            current_event.loc.srv_ref.transport_stream_id    = service->transport_stream_id;
            current_event.loc.srv_ref.original_network_id    = service->original_network_id;

            status = ENGAPIDvbEimGetCurrentEventInfo(&current_event);
        }
        else
        {
            current_event.loc.evt_ref.service_id             = service->service_id;
            current_event.loc.evt_ref.transport_stream_id    = service->transport_stream_id;
            current_event.loc.evt_ref.original_network_id    = service->original_network_id;
            current_event.loc.evt_ref.event_id               = 0;
        }
        if(status == OK)
        {
            status = APIXLocatorEventMake(valid_eventid,&(current_event.loc.evt_ref),&event_locator);
        }
        if(status  ==  OK)
        {
            APIXLocatorMakeFromLocatorEvent((const XLOCATOR_EVENT *)&event_locator, pSource_locator);
        }

        EPGE_DBG((" APPBASE_GetSourceLocatorFromServiceRef status = %d ",    \
            status));

        EPGE_EXIT_DBG((" APPBASE_GetSourceLocatorFromServiceRef"));
        return status;
    }

STATUS
    APPBASE_GetServiceReferenceFromLocator(_in_ LOCATOR *locator, _out_ SERVICE_REF *serv_ref)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("APPBASE_GetSourceLocatorFromServiceRef()"));

        if( (locator->loc_type == LOCATOR_TYPE_DVB_SERVICE)     ||
            (locator->loc_type == LOCATOR_TYPE_DVB_TS_SERVICE) )
        {
            *serv_ref = locator->loc.srv_ref;
            status = OK;
        }
        else if(locator->loc_type== LOCATOR_TYPE_DVB_EVENT)
        {
            serv_ref->original_network_id = locator->loc.evt_ref.original_network_id;
            serv_ref->transport_stream_id = locator->loc.evt_ref.transport_stream_id;
            serv_ref->service_id = locator->loc.evt_ref.service_id;
            status = OK;
        }
        else if(locator->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
        {
            serv_ref->original_network_id = locator->extra_info.ts_evt_ref.original_network_id;
            serv_ref->transport_stream_id = locator->extra_info.ts_evt_ref.transport_stream_id;
            serv_ref->service_id = locator->extra_info.ts_evt_ref.service_id;
            status = OK;
        }
        else if(locator->loc_type == LOCATOR_TYPE_IP_EVENT)
        {
            serv_ref->original_network_id = 0xF0;
            serv_ref->transport_stream_id = locator->extra_info.ts_evt_ref.transport_stream_id;
            serv_ref->service_id = locator->extra_info.ts_evt_ref.service_id;
            status = OK;
        }
        EPGE_EXIT_DBG((" APPBASE_GetSourceLocatorFromServiceRef"));
        return status;
}

STATUS
    APPBASE_GetLocatorFromServiceReference(_in_ SERVICE_REF *serv_ref, _out_ LOCATOR *locator)
    {

        EPGE_ENTRY_DBG(("APPBASE_GetLocatorFromServiceReference()"));

        locator->loc.srv_ref.original_network_id = serv_ref->original_network_id;
        locator->loc.srv_ref.transport_stream_id = serv_ref->transport_stream_id;
        locator->loc.srv_ref.service_id = serv_ref->service_id;
        locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;

        EPGE_EXIT_DBG(("APPBASE_GetLocatorFromServiceReference"));

        return OK;
    }

STATUS APPBASE_GetNextString(_in_ UBYTE *src,_out_ UBYTE *dest,_in_ UBYTE delim,_out_ ULONG *offset)
{
    STATUS status = NOT_OK;
    UBYTE indx = 0;

    *offset = 0;
    EPGE_DBG(("APPBASE_GetNextString: Input String is %s", src));
    while ((src[indx]!= '\0') && (delim != src[indx]))
    {
        dest[indx] = src[indx];
        indx++;
    }

    if (strlen((const char *)dest))
    {
        status = OK;
        *offset = indx;
        dest[indx] = '\0';
    }
    EPGE_DBG(("APPBASE_GetNextString: returns status %d", status));
    return status;
}

void APPBASE_ReadLineFromRawData(_in_ UBYTE *raw_data,_in_ UBYTE read_length,
    _in_ ULONG data_size,_in_out_ ULONG *offset,_out_ UBYTE *line_data)
{
    UBYTE count = 0;

    if((*offset + read_length) > data_size)
    {
        read_length = data_size - *offset;
    }

    for (count = 0;count < read_length; count++)
    {
        if (raw_data[count] == '\n')
        {
           *offset += count+1;
           break;
        }
        else
        {
            line_data[count] = raw_data[count];
        }
    }
    line_data[count+1] = '\0';
    EPGE_DBG(("APPBASE_ReadLineFromRawData: Line Data %s", line_data));
}

void APPBASE_RemoveCharFromString(_in_out_ UBYTE* string, _in_ UBYTE rmv_char)
{
    USHORT str_len = strlen((const char *)string);
    USHORT indx = 0;

    EPGE_DBG(("APPBASE_RemoveCharFromString: Input String is %s , Character to be removed from the String is %c", string, rmv_char));

    while(string[indx] != '\0')
    {
        if(string[indx] == rmv_char)
        {
            memmove((string+indx), (string+indx+1), (str_len-indx));
            --str_len;
        }
        else
        {
            indx++;
        }
    }
    EPGE_DBG(("APPBASE_RemoveCharFromString: Output String after removing the Char is %s", string));
}

USHORT APPBASE_ParseHex(_in_ UBYTE *pURL)
{
    USHORT ret=0;
    UBYTE numbytes=0;

        while (IS_HEX(*pURL) && (numbytes < 4))
        {
            ret*=16;
            ret+=(USHORT)HEX_TO_DEC(*pURL);
            (pURL)++;
            numbytes++;
        }

    EPGE_DBG(("APPBASE_ParseHex: Returns %d", ret));

    return(ret);
}

/*
APPBASE_RegisterAlarmClient: Registers  the Alarm client
Note:The register function should not be called under the handler call back context
*/
STATUS APPBASE_RegisterAlarmClient(UBYTE client_id, APPBASE_ALARM_EVENT_HANDLER event_handler,ULONG *client_handle)
{
    STATUS      status = OK;
    UBYTE       event_list_index = 0 ;

    EPGE_ENTRY_DBG(("APPBASE_RegisterAlarmClient()"));
    EPGE_DBG(("APPBASE_RegisterAlarmClient -> Called client_id = %d", client_id));

    if ( (event_handler != NULL) && (client_handle != NULL) && (IsAlarmClientRegistered(client_id) == FALSE) )
    {
        /* Register the alarm client */
        for (event_list_index = 0 ; event_list_index < APPMGR_MAX_ALARM_CLIENTS; event_list_index ++ )
        {
            if (f_alarm_client_data[event_list_index].in_use == FALSE )
            {
                f_alarm_client_data[event_list_index].client_id = client_id;
                f_alarm_client_data[event_list_index].handler = event_handler;
                f_alarm_client_data[event_list_index].in_use = TRUE;
                *client_handle = GENERATE_CLIENT_HANDLE(client_id,event_list_index);
                EPGE_DBG(("APPBASE_RegisterAlarmClient -> Registered client_id = %d & client_handle = %u ", client_id,*client_handle));
                break;
            }
        }

        if (event_list_index == APPMGR_MAX_ALARM_CLIENTS)
        {
            status = ERROR;
            EPGE_ERROR_DBG((" APPBASE_RegisterAlarmClient -- No Slot to register client"));
        }
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG((" APPBASE_RegisterAlarmClient -- Invalid registration"));
    }

    EPGE_EXIT_DBG(("APPBASE_RegisterAlarmClient()"));
    return status;
}

/*
APPBASE_UnRegisterAlarmClient: Unregisters the Alarm client
Note:The unregister function should not be called under the handler call back context
*/
STATUS APPBASE_UnRegisterAlarmClient(ULONG client_handle)
{
    STATUS      status = ERROR;
    UBYTE       client_index = (UBYTE)GET_CLIENT_INDEX(client_handle) ;
    UBYTE       client_id = (UBYTE)GET_CLIENT_ID(client_handle);

    EPGE_ENTRY_DBG(("APPBASE_UnRegisterAlarmClient()"));
    EPGE_DBG(("APPBASE_UnRegisterAlarmClient -> Called client_handle = %u", client_handle));

    if (client_index < APPMGR_MAX_ALARM_CLIENTS )
    {
        if (client_handle != INVALID_CLIENT_HANDLE &&
            f_alarm_client_data[client_index].in_use == TRUE &&
            f_alarm_client_data[client_index].client_id == client_id)
        {
            EPGE_DBG(("APPBASE_UnRegisterAlarmClient -> Unregister Client = %d ", client_id));
            f_alarm_client_data[client_index].in_use = FALSE;
            f_alarm_client_data[client_index].client_id = INVALID_CLIENT_ID;
            f_alarm_client_data[client_index].handler = NULL;
            f_alarm_client_data[client_index].flags = ALARM_TIMER_STATE_RESET;
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG((" APPBASE_UnRegisterAlarmClient -- Invalid Slot to UnRegisterAlarmClient"));
    }

    EPGE_EXIT_DBG(("APPBASE_UnRegisterAlarmClient()"));
    return status;
}

/* APPBASE_SetAlarmCall: Sets the alarm for multiple clients */
STATUS APPBASE_SetAlarmCall(ULONG client_handle, ULONG duration)
{
    STATUS status = OK;
    ULONG curr_ticks = 0;
    ULONG diff_ticks = 0;
    UBYTE client_id = (UBYTE)GET_CLIENT_ID(client_handle);
    USHORT client_index = (UBYTE)GET_CLIENT_INDEX(client_handle);

    EPGE_ENTRY_DBG((" APPBASE_SetAlarmCall"));
    EPGE_DBG((" APPBASE_SetAlarmCall for client_handle = %u client_id = %d && duration = %ld",client_handle,client_id, duration));

    if (client_index < APPMGR_MAX_ALARM_CLIENTS)
    {
        /* Is this Alarm client registered */
        if ( client_handle == INVALID_CLIENT_HANDLE ||
             f_alarm_client_data[client_index].in_use != TRUE ||
             f_alarm_client_data[client_index].client_id != client_id )
        {
            status = ERROR;
            return status;
        }

        /* set alarm with duration as 0 - to stop alarm for that client */
        f_alarm_client_data[client_index].flags = (duration == 0) ? ALARM_TIMER_STATE_RESET : ALARM_TIMER_STATE_SET;
        f_alarm_client_data[client_index].client_id = client_id;
        f_alarm_client_data[client_index].duration = duration;

        if (f_is_in_alarm_cbk_context == FALSE)
        {
            APIGetOSTime(&curr_ticks);
            diff_ticks = curr_ticks - f_last_ticks;
            f_last_ticks = curr_ticks;

            /* Update the timers & later it will be notifed in APPBASE_AlarmCallHandler()  */
            for (client_index = 0; client_index < APPMGR_MAX_ALARM_CLIENTS; client_index++)
            {
                /* update all client running timers other than the current client who called this API */
                if (( diff_ticks != 0) &&
                    (client_id != f_alarm_client_data[client_index].client_id) &&
                    (f_alarm_client_data[client_index].flags & ALARM_TIMER_STATE_SET) == ALARM_TIMER_STATE_SET)
                {
                    /* Reduce ticks past from client structure */
                    if (f_alarm_client_data[client_index].duration > diff_ticks)
                    {
                        f_alarm_client_data[client_index].duration -= diff_ticks;
                    }
                    else
                    {
                        f_alarm_client_data[client_index].duration = 0;
                        f_alarm_client_data[client_index].flags |= ALARM_TIMER_STATE_EXPIRED;
                    }
                }

                /* Find the minimum duration */
                if ( ((f_alarm_client_data[client_index].flags & ALARM_TIMER_STATE_SET) == ALARM_TIMER_STATE_SET) &&
                     ((f_alarm_client_data[client_index].flags & ALARM_TIMER_STATE_EXPIRED) != ALARM_TIMER_STATE_EXPIRED) )
                {
                    if ((duration == 0) ||
                        ( (f_alarm_client_data[client_index].duration != 0) && (duration > f_alarm_client_data[client_index].duration) ))
                    {
                        duration = f_alarm_client_data[client_index].duration;
                    }
                }
            }/* end for (client_index = 0; .. */

            /* For the smallest duration - set with M/w */
            APISetAlarmCall(duration);
            EPGE_DBG(("APPBASE_SetAlarmCall APISetAlarmCall f_last_ticks [%ld] duration [%ld] ",f_last_ticks,duration));
        }/* end if ((f_is_in_alarm_cbk_context == FALSE) */
    }
    else
    {
        EPGE_ERROR_DBG((" APPBASE_SetAlarmCall -- Invalid Slot to RegisterAlarmClient"));
    }

    EPGE_EXIT_DBG((" APPBASE_SetAlarmCall"));
    return status;
}

/* APPBASE_AlarmCallHandler: EV_ALARM_CALL event will trigger this function.
    1. Get current time - take a difference - decrement all remaining alarms.
    2. Set the minimum alarm with M/w
    3. Callback expired alarms.
*/
STATUS APPBASE_AlarmCallHandler(ULONG event, void *payload)
{
    ULONG curr_ticks = 0;
    ULONG diff_ticks = 0;
    UBYTE client_index = 0;
    ULONG duration = 0;

    EPGE_ENTRY_DBG((" APPBASE_AlarmCallHandler"));

    APIGetOSTime(&curr_ticks);
    diff_ticks = curr_ticks - f_last_ticks;
    f_last_ticks = curr_ticks;

    EPGE_DBG(("APPBASE_AlarmCallHandler with diff_ticks %ld && f_last_ticks = %ld ",diff_ticks,f_last_ticks));

    f_is_in_alarm_cbk_context = TRUE;
    for (client_index = 0; client_index < APPMGR_MAX_ALARM_CLIENTS; client_index++)
    {
        if ( (f_alarm_client_data[client_index].flags & ALARM_TIMER_STATE_SET) == ALARM_TIMER_STATE_SET)
        {
            /* Reduce ticks past from client structure */
            if (f_alarm_client_data[client_index].duration > diff_ticks)
            {
                f_alarm_client_data[client_index].duration -= diff_ticks;
            }
            else /* If it is already past set it as expired */
            {
                EPGE_DBG(("APPBASE_AlarmCallHandler before NotifyExpiredAlarm"));
                NotifyExpiredAlarm(client_index);
                EPGE_DBG(("APPBASE_AlarmCallHandler After NotifyExpiredAlarm "));
            }
        }

        /* Find the minimum duration */
        if ( ((f_alarm_client_data[client_index].flags & ALARM_TIMER_STATE_SET) == ALARM_TIMER_STATE_SET) &&
             ((f_alarm_client_data[client_index].flags & ALARM_TIMER_STATE_EXPIRED) != ALARM_TIMER_STATE_EXPIRED) )
        {
            if ((duration == 0) ||
                ( (f_alarm_client_data[client_index].duration != 0) && (duration > f_alarm_client_data[client_index].duration) ))
            {
                duration = f_alarm_client_data[client_index].duration;
            }
        }
    }
    f_is_in_alarm_cbk_context = FALSE;

    if(duration != 0)
    {
        EPGE_DBG(("APPBASE_AlarmCallHandler APISetAlarmCall called for duration [%ld] ",duration));
        APISetAlarmCall(duration);
    }

    EPGE_EXIT_DBG((" APPBASE_AlarmCallHandler"));
    return OK;
}

USHORT APPBASE_GetAbsoluteDifference(_in_ USHORT value1, _in_ USHORT value2)
{
    USHORT abs_diff = 0;

    abs_diff  = (value1 <= value2)? (value2 - value1) : (value1 - value2) ;
    return abs_diff;
}

void APPBASE_GetServiceLocatorFromEventLocator(_in_ LOCATOR *loc, _out_ LOCATOR *srv_loc)
{
    ((srv_loc->loc).srv_ref).service_id          = ((loc->loc).evt_ref).service_id           ;
    ((srv_loc->loc).srv_ref).transport_stream_id = ((loc->loc).evt_ref).transport_stream_id  ;
    ((srv_loc->loc).srv_ref).original_network_id = ((loc->loc).evt_ref).original_network_id  ;
    /* Service locator cannot be LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB.
      * ULive00751453 - Oslo-STB does not tune to booked event when reminder is set from Event genre grid. */
    if (loc->extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB)
    {
        srv_loc->extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_SI;
    }
    else
    {
        srv_loc->extra_info.cache_info.cache_type = loc->extra_info.cache_info.cache_type;
    }
    srv_loc->extra_info.cache_info.cache_index = loc->extra_info.cache_info.cache_index;

    if(loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        srv_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
    }
    else if(loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
    {
        srv_loc->loc_type = LOCATOR_TYPE_DVB_REF_SERVICE ;
    }
    else
    {
        EPGE_ERROR_DBG(("APPBASE_GetServiceLocatorFromEventLocator -- Invalid event locator type "));
    }
}


/*
 * Checks whether any key pressed during standby warning period
 */
ULONG APPBASE_ConvertHoursToSeconds(USHORT hours)
{
    ULONG seconds = 0;

    EPGE_DBG(("convertHoursToSeconds: hours: %u", hours));

    seconds = ((ULONG)hours % 100) * SECONDS_PER_MINUTE;
    seconds +=((ULONG)hours / 100) * SECONDS_PER_HOUR;

    EPGE_DBG(("convertHoursToSeconds: return value: %u", seconds));

    return seconds;
}

/*
 * checks the given time is valid or not
 */
BOOLEAN APPBASE_IsValidTime(USHORT hours)
{
    BOOLEAN retval = FALSE;

    EPGE_DBG(("isValidTime: input hour: %u", hours));

    if(((hours % 100) <= (MINUTES_PER_HOUR-1)) &&
            ((hours / 100) <= (HOURS_PER_DAY-1)))
    {
        retval = TRUE;
    }

    EPGE_DBG(("isValidTime: return value: %u", retval));

    return retval;
}

void APPBASE_ConvertJupiterDateToSeconds(
    _in_ USHORT year, _in_ UBYTE month, _in_ UBYTE day,
    _in_ UBYTE hours, _in_ UBYTE min, _in_ USHORT secs, _out_ ULONG *seconds)
{
    ULONG jupiter_mjd = 0;
    UBYTE leap = 0;

    EPGE_ENTRY_DBG(("APPBASE_ConvertJupiterDateToSeconds"));
    EPGE_DBG(("APPBASE_ConvertJupiterDateToSeconds: year[%d] month[%d] date[%d] Hr[%d] Min[%d] Sec[%d]",
        year, month, day, hours, min, secs));

    /* Put year and month into suitable format for MJD conversion */
    year -= 1900;      /* Years since 1900 */

    if(month < 3)      /*If month is January or February*/
    leap = 1;
    else
    leap = 0;

    /* Convert from YMD to MJD according to Annex C of DVB spec ETSI EN 300 468 */
    /* Note that truncation caused by lines 2 and 3 is deliberate */
    jupiter_mjd =  14956 + day;
    jupiter_mjd += ((year - leap) * 36525 ) / 100;
    jupiter_mjd += ((month + 1 + (leap * 12)) * 306001 ) / 10000;

    /* Now subtract MJD of 01 Jan 1970 to get days since 1970 */
    jupiter_mjd -= MJD_01JAN1970;

    *seconds = jupiter_mjd*24*60*60;

    *seconds += ((hours*60 + min)*60 + secs);

    EPGE_DBG(("APPBASE_ConvertJupiterDateToSeconds: Seconds[%lu]", *seconds));

    EPGE_EXIT_DBG((" APPBASE_ConvertJupiterDateToSeconds"));
}

/* Checks whether given UTC time is lesser that current UTC time */
BOOLEAN APPBASE_IsTimeExpired(_in_ ULONG ansi_time)
{
    NDS_TIME      current_time          = {0};
    NDS_TIME      exp_nds_time   = {0};
    XBOOL         is_time_expired     = FALSE;

    APIGetUtcNdsCurrentTime(&current_time);
    APIAnsiTimeTypeToNdsTime(&ansi_time, &exp_nds_time);

    if(APPBASE_TimeDiff(current_time, exp_nds_time) > 0)
    {
        is_time_expired = TRUE;
    }

    return is_time_expired;
}

/* Returns count of secs passed from the Engine boots up.*/
ULONG APPBASE_GetTimeFromBootup(void)
{
    return f_time_from_bootup;
}

/*Callback Function which is triggered when Timer expires */
static void TIMERUTIL_Callback(_in_ ULONG timer_id, _in_ TAG user_data)
    {
        AP_EV_TIMER_PAYLOAD    payload;

        payload.timer_id= timer_id;

        payload.user_data= user_data;

        APISendSelfEvent(AP_EV_MISC_TIMER_EXPIRED, &payload, sizeof(payload));

        EPGE_DBG(("TIMERUTIL_Callback "));
    }

#ifdef FEATURE_ACCOUNT_BALANCE
/* Check whether valid system time is available */
BOOLEAN APPBASE_IsValidSystemTimeAvailable(void)
{
    BOOLEAN valid = FALSE;

    if (f_previous_time != INVALID_TIME || (APPBASE_IsSystemTimeAvailable() == TRUE))
    {
        valid = TRUE;
    }
    return valid;
}
#endif /* FEATURE_ACCOUNT_BALANCE */

/* NotifyExpiredAlarm: Just handle expired alarms by calling the call back function  */
static void NotifyExpiredAlarm(UBYTE client_index)
{
    f_alarm_client_data[client_index].flags = ALARM_TIMER_STATE_RESET;
    if (f_alarm_client_data[client_index].handler != NULL)
    {
        EPGE_DBG(("NotifyExpiredAlarm -> Notifying to Client ID = %d ", f_alarm_client_data[client_index].client_id));
        f_alarm_client_data[client_index].handler();
    }
}

#if defined (FEATURE_AUTO_STANDBY) || defined(FEATURE_AUTO_STANDBY_REBOOT) || defined (FEATURE_PERIODIC_REBOOT)
/*
 * Check whether the box in operating period or not , if TOT is not received , this
 * method will always return in_range as false
 */
BOOLEAN APPBASE_IsBoxWithinOperatingPeriod(_in_ ULONG start_time, _in_ ULONG end_time)
{
    STATUS status = ERROR;
    BOOLEAN in_range = FALSE;
    NDS_TIME current_time = {0};

    EPGE_DBG(("APPBASE_IsBoxWithinOperatingPeriod"));

    status = APIGetLocalNdsCurrentTime(&current_time);
    if (status == OK)
    {
        /* Eg: start time is 21:00 and end time is 09:00 */
        if (start_time > end_time)
        {
            if ((current_time.mutc <= end_time) || (current_time.mutc >= start_time))
            {
                in_range = TRUE;
            }
        }
        else
        {
            /* Eg: start time is 20:00 and end time is 22:00 */
            if ((current_time.mutc >=start_time) && (current_time.mutc <= end_time))
            {
                in_range = TRUE;
            }
        }
    }
    EPGE_DBG(("APPBASE_IsBoxWithinOperatingPeriod: Return in_range : %s",
        (in_range == TRUE) ? "TRUE":"FALSE"));
    return in_range;
}
#endif
/*
IsAlarmClientRegistered: Checks if the given client_id is an registerd alarm client
*/
static BOOLEAN IsAlarmClientRegistered(UBYTE client_id)
{
    BOOLEAN     ret = FALSE;
    UBYTE       event_list_index = 0 ;

    for (event_list_index = 0; event_list_index < APPMGR_MAX_ALARM_CLIENTS; event_list_index ++ )
    {
        if (f_alarm_client_data[event_list_index].in_use == TRUE &&
            f_alarm_client_data[event_list_index].client_id == client_id)
        {
            EPGE_DBG(("IsAlarmClientRegistered -> Already registered Client = %d ", client_id));
            ret = TRUE;
            break;
        }
    }

    return ret;
}

static char* parse_fileName(const char* szFilename)
{
    USHORT  length      = 0     ;
    char * dest     = NULL  ;

    for (length = strlen(szFilename); length > 0 ; length--)
    {
        if((szFilename[length] == '\\')||(szFilename[length] == '/'))
            break;
    }
    dest = (char *)(szFilename + length + 1) ;

    return dest;
}

static LONG UpdateTimeFromBootup(void)
{
    ULONG   curr_time       = 0;
    LONG    diff_time       = 1;    /* default 1 Sec */

    if (APPBASE_IsSystemTimeAvailable())
    {
        if (f_previous_time == INVALID_TIME)
        {
            ENGAPIAppBaseGetCurrentUTCTimeAsLong(&f_previous_time);
            f_time_from_bootup++;
        }
        else
        {
           ENGAPIAppBaseGetCurrentUTCTimeAsLong(&curr_time);
           diff_time = (LONG)curr_time - (LONG)f_previous_time;
           if (diff_time)
           {
                f_time_from_bootup += diff_time;
                f_previous_time = curr_time;
           }
        }
    }
    else
    {
        f_time_from_bootup++;
    }
    return diff_time;
}


static BOOLEAN ConvertFromHexaToByteArray(_in_ const UBYTE *src_in_hex,
                                                    _out_ BASE64_BYTE_STRING *bytes64_data)
{
    const UBYTE *ptr_base = NULL;
    USHORT value_rhs = 0;
    USHORT value_lhs = 0;
    int no_of_digits = 0;
    int i = 0;
    BOOLEAN is_conversion_success = FALSE;

    while (1)
    {
        /* Verify all are valid hexa-decimal digits */
        for (ptr_base = src_in_hex; *ptr_base != '\0'; ptr_base++)
        {
            if (!IS_HEX(*ptr_base)) {
                EPGE_ERROR_DBG(("Invalid hex digit: %c \n", *ptr_base));
                return is_conversion_success;
            }
            no_of_digits++;
        }

        /* Verify count is EVEN */
        if (no_of_digits % 2 == 1) {
            EPGE_ERROR_DBG(("Error: odd number of hex digits \n"));
            break;
        }

        bytes64_data->base64_str_size = no_of_digits / 2;
        if ((bytes64_data->base64_str_ptr = APIMalloc(bytes64_data->base64_str_size)) == NULL) {
            EPGE_ERROR_DBG(("APIMalloc failed : couldn't allocate memory for bytes \n"));
            break;
        }

        for ( i = 0; i < bytes64_data->base64_str_size; i++) {
            value_rhs = (USHORT) HEX_TO_DEC(src_in_hex[2*i + 0]);
            value_lhs = (USHORT) HEX_TO_DEC(src_in_hex[2*i + 1]);
            bytes64_data->base64_str_ptr[i] = (UBYTE) (value_rhs << 4 | value_lhs);
        }
        is_conversion_success = TRUE;
        break;
    };

    return is_conversion_success;
}

static void ConvertByteArrayToBase64(_in_ BASE64_BYTE_STRING bytes,
                                _out_ UBYTE *out_base64_ptr, _out_ USHORT *dest_length)
{
    /*             3->4 encoding               *
     *  ((char) 3*8bits -> (char) 4*6bits)     *
     *         Padding is also done            */
    int num_triplets = (bytes.base64_str_size + 2) / 3;  /* (char) 3*8 bits */
    int buffer_size  = 4 * num_triplets + 1;             /* (char) 4*6 bits */
    int i = 0;
    ULONG byte_a, byte_b, byte_c, value = 0;
    BYTE *base64_ptr = (BYTE *)out_base64_ptr;

    for (i = 0; i < num_triplets; i++)
    {
        byte_a = bytes.base64_str_ptr[3*i + 0];
        byte_b = 3*i + 1 < bytes.base64_str_size ? bytes.base64_str_ptr[3*i + 1] : 0;
        byte_c = 3*i + 2 < bytes.base64_str_size ? bytes.base64_str_ptr[3*i + 2] : 0;

        value = byte_a << 16 | byte_b << 8 | byte_c;

        (base64_ptr)[4*i + 0] = f_app_base64_mapping[value >> 18 & APPBASE_64_MASK];
        (base64_ptr)[4*i + 1] = f_app_base64_mapping[value >> 12 & APPBASE_64_MASK];
        (base64_ptr)[4*i + 2] = f_app_base64_mapping[value >>  6 & APPBASE_64_MASK];
        (base64_ptr)[4*i + 3] = f_app_base64_mapping[value >>  0 & APPBASE_64_MASK];

        if (3*i + 1 >= bytes.base64_str_size)
        {
            (base64_ptr)[4*i + 2] = APPBASE_64_PADDING;
        }
        if (3*i + 2 >= bytes.base64_str_size)
        {
            (base64_ptr)[4*i + 3] = APPBASE_64_PADDING;
        }
    }

    (base64_ptr)[buffer_size - 1] = '\0';
    *dest_length = buffer_size - 1;
    return ;
}


/*
For issue ULive00885851 : UpdateTimeFromBootup() will be called before setting any timer,
that is the static variable 'f_time_from_bootup' will be made sync with the system time
before the timer is being set. If system time is not available till the timer is set,
then the same problem will happen again.
If this happens in future, the variable 'f_time_from_bootup' should be made sync with
system time by having the logic with the os ticks as following.

{
    ULONG new_os_ticks;
    static ULONG old_os_ticks = 0;
    ULONG change_in_seconds = 0;

    APIGetOSTime(&new_os_ticks);

    if (new_os_ticks > old_os_ticks)
    {
        change_in_seconds = (new_os_ticks - old_os_ticks) / TICKS_PER_SECOND;
        old_os_ticks = old_os_ticks + (change_in_seconds * 100);
    }
    else
    {
        change_in_seconds = ((ULONG)(-1) - old_os_ticks + new_os_ticks) / TICKS_PER_SECOND;
        old_os_ticks = (change_in_seconds - (((ULONG)(-1) - old_os_ticks) / TICKS_PER_SECOND)) ?
                       (new_os_ticks - ((((ULONG)(-1) - old_os_ticks) + new_os_ticks) % TICKS_PER_SECOND)) :
                       (old_os_ticks + ((((ULONG)(-1) - old_os_ticks) / TICKS_PER_SECOND) * TICKS_PER_SECOND));
    }

    return change_in_seconds;
}
*/

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
static void ConvertEngOriginTypeToCUSource(_in_ CONTENT_ORIGIN_TYPE origin_type,
            _out_ CU_CONTENT_SOURCE* content_source)
    {
        EPGE_DBG(("MapOriginType: origin_type = %ld", origin_type));

        switch (origin_type)
        {
            case ORIGIN_TYPE_LOCAL:
                *content_source = CU_CONTENT_SOURCE_LOCAL;
                break;

            case ORIGIN_TYPE_HOME_NETWORK:
                *content_source = CU_CONTENT_SOURCE_HN;
                break;

            case ORIGIN_TYPE_REMOTE_NETWORK:
                *content_source = CU_CONTENT_SOURCE_CMDC;
                break;
            default:
                *content_source = ORIGIN_TYPE_LOCAL;
                EPGE_ERROR_DBG(("ConvertEngOriginTypeToCUSource: Unhandled origin type!"));
                break;
        }
        EPGE_DBG(("ConvertEngOriginTypeToCUSource() <content source = %d>", *content_source));
    }

/*******************************************************************************
 *  Function Name : DecodeIntDataFromBuffer
 *  Description   : Decodes any content reference of type integer from content identifier
 *
 *  Parameters    : [in] buffer => String from which int data has to be decoded
 *                  [in] data_prefix => Prefix for desired integer data
 *                  [out]data => Integer Data
 *  Changes       :
 *  Returns       : OK => If integer data is fetched successfully
 *                  ERROR => Failure
 ******************************************************************************/
static STATUS DecodeIntDataFromBuffer(UBYTE *buffer, const UBYTE *data_prefix,ULONG *data)
{
    STATUS status = ERROR;
    UBYTE num_data_read = 0;
    if(strstr((char *)buffer,(char *)data_prefix) == (char *)buffer)
    {
        buffer += strlen((char *)data_prefix);
        num_data_read = sscanf((char *)buffer,"%lu",data);
        if(num_data_read > 0)
        {
            status = OK;
            EPGE_DBG(("DecodeIntDataFromBuffer: Data read: %lu",*data));
        }
    }
    return status;
}

#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

#ifdef FEATURE_DRM_ABR_VOD
#define FF_ARRAY_ELEMS(X) (sizeof(X) / sizeof((X)[0]))
static const UBYTE hfecm_map[] =
{
    0x3e, 0xff, 0xff, 0xff, 0x3f, 0x34, 0x35, 0x36,
    0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x01,
    0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09,
    0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11,
    0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x1a, 0x1b,
    0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23,
    0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b,
    0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33
};

int hfecm_base64_decode(UBYTE *out, const UBYTE *in, int out_size)
{
    int i, v;
    UBYTE *dst = out;
    unsigned int index = 0;

    v = 0;
    for (i = 0; in[i] && in[i] != '='; i++)
    {
        index = in[i]-43;
        if (index >= FF_ARRAY_ELEMS(hfecm_map) || hfecm_map[index] == 0xff)
        {
            return -1;
        }
        v = (v << 6) + hfecm_map[index];
        if (i & 3)
        {
            if (dst - out < out_size)
            {
                *dst++ = v >> (6 - 2 * (i & 3));
            }
        }
    }

    return dst - out;

}
#endif /* FEATURE_DRM_ABR_VOD */


/*****************************************************************************
Function:      APPBASE_ExtractBitsFromUByte
Description:
               Extract value corresponding to the byte mask shifted to the
               LS position.
               eg a mask of 0x80 is the top bit of the byte, the value 0 or 1
               is returned.

Parameters:
               gif_data - The beginning of the GIF data stream.
               data_offset - offset into the GIF data stream to extract info
                             from.
               mask   - mask of bits to calculate value.
               increment - if TRUE increment the data_offset
Returns:       Value of bits in mask
*****************************************************************************/

 UBYTE APPBASE_ExtractBitsFromUByte(UBYTE mask, UBYTE data)
{
    UBYTE ret_val;
    if(!((mask >= 1) && (mask <= 8)))
    {
        return ERROR;
    }

    ret_val = data & mask;

    while ((mask & 0x01) == 0) /* Keep shifting right until the LS bit of the mask reaches bit 0 */
    {
        mask = mask>>1;
        ret_val = ret_val >>1;
    }

    return(ret_val);
}

/***************************************************************************/
/* Function: APPBASE_GetClientId                                           */
/*                                                                         */
/* Description: Function to get the client ID based on the smart card Id   */
/*                                                                         */
/* Returns: returns OK if success, else ERROR on failure                   */
/*                      :                                                  */
/* Parameters:  _out_ client_id_str call by reference the max length       */
/*                            should be CLIENT_ID_LENGTH                   */
/***************************************************************************/
STATUS APPBASE_GetClientId(_out_ UBYTE *client_id_str)
{
    STATUS status = ERROR;
    ULONG card_id = 0;
    STORAGE_RECOMMENDATION_SETTINGS recommendation_settings = {0};
    BOOLEAN is_paired = FALSE;

    /* If recommendation setting is defined and enabled_status is FALSE or
     * card not paired then we need to send card id to zero. */
    if (client_id_str != NULL )
    {
        if ((OK == STORAGE_API_GetRecommendationSettings(&recommendation_settings)) &&
            ((recommendation_settings.enabled_status == RECOMMENDATION_STATUS_DISABLED)  ||
            ((OK == ENGAPIVideoguardGetSmartCardPairedStatus(&is_paired)) && (is_paired == FALSE))))
        {
            card_id = 0;
            status = OK;
            EPGE_DBG(("APPBASE_GetClientId: Append card id as zero"));
        }
        else
        {
            status = VIDEOGUARD_GetSmartCardID(&card_id);
            EPGE_DBG(("APPBASE_GetClientId: VIDEOGUARD_GetSmartCardID: card Id: [%d] status = [%d]",
                    card_id,status));
        }

        if (status == OK)
        {
            /* status returned from this function will be always OK */
            status = APPBASE_Itoa(card_id, client_id_str, DECIMAL_BASE);
        }
        else
        {
            EPGE_DBG(("APPBASE_GetClientId: VIDEOGUARD_GetSmartCardID status = [%d]",
                status));
        }
    }
    return status;
}

static void ClearAllSecondTimers(void)
{
    UBYTE timer_index = 0;

    for ( ;timer_index < NUMTIMERS; timer_index++)
    {
        f_timers[timer_index] = NULL;
    }
    f_previous = 0; /* Reset previous timer index to zero */
    f_time_from_bootup = INVALID_TIME;
    f_previous_time = INVALID_TIME;
}

static STATUS ClearAllMiliSecondTimers(void)
{
    STATUS status = OK;
    TIMER_NODE *head = f_timerlist_head;
    TIMER_NODE *temp = NULL;

    while (head != NULL)
    {
        status |= APIClearTimerCallback(head->timer_id);
        EPGE_DBG(("clearAllMiliSecondTimers: APIClearTimerCallback: status = %d",status));
        temp = head;
        head = head->next;
        APIFree(temp);
    }
    f_timerlist_head = NULL;

    return status;
}

static BOOLEAN IsContinuingUTF8Chars(_in_ UBYTE     *utf8_string,
                                     _in_ USHORT    utf8_string_len,
                                     _in_ UBYTE     num_continuing_bytes)
{
    BOOLEAN continuing_chars = TRUE;
    UBYTE   num_utf8_bytes = num_continuing_bytes;

    if (utf8_string_len < (num_utf8_bytes + 1)) /* +1 for Including first byte */
    {
        EPGE_ERROR_DBG(("IsContinuingUTF8Chars: not getting enough length"));
        return FALSE;
    }

    while (num_utf8_bytes > 0)
    {
        if (!IS_UTF8_CONTINUING_CHAR(utf8_string[num_utf8_bytes]))
        {
            EPGE_ERROR_DBG(("IsContinuingUTF8Chars: not found"));
            continuing_chars = FALSE;
            break;
        }
        -- num_utf8_bytes;
    }
    return continuing_chars;
}

void APPBASE_CheckandGetUTF8CharFromString(_in_ UBYTE   *utf8_string,
                                           _in_ USHORT  utf8_string_len,
                                           _out_ USHORT *utf8_char_len)
{
    if (utf8_string[0] <= 0x7FU)
    {
        /* If utf8_string[0]<=127, utf8_string[0] is ASCII character. */
        *utf8_char_len = 1U;
    }
    else if (((utf8_string[0] & 0xE0U) == 0xC0) && IsContinuingUTF8Chars(utf8_string, utf8_string_len, 1U))
    {
        /* A sequence of 110xxxxx and 10xxxxxx? */
        *utf8_char_len = 2U;
    }
    else if (((utf8_string[0] & 0xF0U) == 0xE0U) && IsContinuingUTF8Chars(utf8_string, utf8_string_len, 2U))
    {
        /* A sequence of 1110xxxx,10xxxxxx and 10xxxxxx ? */
        *utf8_char_len = 3U;
    }
    else if (((utf8_string[0] & 0xF8U) == 0xF0U) && IsContinuingUTF8Chars(utf8_string, utf8_string_len, 3U))
    {
        /* A sequence of 11110xxx,10xxxxxx,10xxxxxx and 10xxxxxx ? */
        *utf8_char_len = 4U;
    }
    else if (((utf8_string[0] & 0xFCU) == 0xF8U) && IsContinuingUTF8Chars(utf8_string, utf8_string_len, 4U))
    {
        /* A sequence of 111110xx,10xxxxxx,10xxxxxx,10xxxxxx,10xxxxxx ? */
        *utf8_char_len = 5U;
    }
    else if (((utf8_string[0] & 0xFEU) == 0xFCU) && IsContinuingUTF8Chars(utf8_string, utf8_string_len, 5U))
    {
        /* A sequence of 1111110x,10xxxxxx,10xxxxxx,10xxxxxx,10xxxxxx and 10xxxxxx ? */
        *utf8_char_len = 6U;
    }
    else
    {
        /* Error, no valid case detected*/
        *utf8_char_len = 0U;
    }
}

BOOLEAN APPBASE_CheckUTF8StringPresent(_in_ UBYTE *string)
{
    BOOLEAN valid = FALSE;
    USHORT  utf8_string_len = 0;
    USHORT  utf8_char_len = 0;
    USHORT  string_index = 0;;

    EPGE_ENTRY_DBG("APPBASE_CheckUTF8StringPresent");

    if (OK == APIStrLen(string, &utf8_string_len))
    {
        /* start at the beginning of the string */
        string_index = 0;
        while (string_index < (utf8_string_len - 1)) /* -1 for ignoring NULL bytes */
        {
            APPBASE_CheckandGetUTF8CharFromString(&string[string_index],
                            (utf8_string_len - string_index), &utf8_char_len);
            if (utf8_char_len > 1)
            {
                EPGE_DBG(("string is utf-8 at position %d, string at i ='%s'",
                        string_index, &string[string_index]));
                valid = TRUE;
                break;
            }
            else if (utf8_char_len == 0)
            {
                /*if its other then utf-8 and ASCII we are skipping it */
                break;
            }
            /* progress the amount of bytes in the string that make up the detected utf-8 char*/
            string_index += utf8_char_len;
        }
    }
    return valid;
}

/*  [CTR-5228]: Previous logic returned TRUE for some non-utf8 strings as utf8,
    resulting in invalid string stored in planner.db without conversion. Hence having this new logic
    for importing data from XCTLG to planner.db. */
BOOLEAN APPBASE_FindUTF8StringPresent(_in_ UBYTE *string, _out_ USHORT *valid_str_len)
{
    BOOLEAN valid = TRUE;
    BOOLEAN is_utf8_string = FALSE;

    if ((NULL == string) || (NULL == valid_str_len))
    {
        return FALSE;
    }

    const unsigned char *bytes = (const unsigned char *)string;
    while (*bytes)
    {
        if (IS_ASCII_CHAR(bytes[0]))
        {
            bytes += 1;
            continue;
        }
        else if (IS_NON_OVERLONG_BYTES(bytes[0], bytes[1]))
        {
            bytes += 2;
            is_utf8_string = TRUE;
            continue;
        }
        else if (IS_EXCLUDING_OVERLONG(bytes[0], bytes[1], bytes[2]) ||
                 IS_STRAIGHT_3_BYTES(bytes[0], bytes[1], bytes[2]) ||
                 IS_EXCLUDING_SURROGATES(bytes[0], bytes[1], bytes[2]))
        {
            bytes += 3;
            is_utf8_string = TRUE;
            continue;
        }
        else if (IS_PLANES_1_3(bytes[0], bytes[1], bytes[2], bytes[3]) ||
                 IS_PLANES_4_15(bytes[0], bytes[1], bytes[2], bytes[3]) ||
                 IS_PLANES_16(bytes[0], bytes[1], bytes[2], bytes[3]))
        {
            bytes += 4;
            is_utf8_string = TRUE;
            continue;
        }
        else
        {
            /* Found non UTF8 character or string might terminated. So breaking the loop */
            valid = FALSE;
            break;
        }
    }
    *valid_str_len = (bytes - string);
    EPGE_DBG(("APPBASE_FindUTF8StringPresent: valid[%d] is_utf8_string[%d] *valid_str_len[%d]", valid, is_utf8_string, *valid_str_len));
    return is_utf8_string;
}

/* Decode alphabet for Base64 */
void APPBASE_Base64Decode(_in_ UBYTE    *input,
                          _in_ USHORT   length,
                          _out_ BYTE    *output,
                          _out_ USHORT  *decoded_size)
{
    USHORT loop_idx = 0;                /* Input BYTE loop counter */
    int  ptr = 0;                       /* Output BYTE array index pointer */
    BYTE op = 0;                        /* buffer for output BYTE being formed */
    int  opb = 0;                       /* Number of bits valid in the output BYTE buffer */
    int output_size = (length * 3 ) / 4;/* The size of the output data */
    int extra_bytes_len = 0;
    BYTE index;
    BYTE decoded_val;
    BYTE *rc;

    static BYTE base64_decode[] =   { -1, -1, -1, 62, -1, -1, -1, 63, /* 28 .. 2F */
                                     52, 53, 54, 55, 56, 57, 58, 59, /* 30 .. 37 */
                                     60, 61, -1, -1, -1, -1, -1, -1, /* 38 .. 3F */
                                     -1,  0,  1,  2,  3,  4,  5,  6, /* 40 .. 47 */
                                      7,  8,  9, 10, 11, 12, 13, 14, /* 48 .. 4F */
                                      15, 16, 17, 18, 19, 20, 21, 22, /* 50 .. 57 */
                                      23, 24, 25, -1, -1, -1, -1, -1, /* 58 .. 5F */
                                      -1, 26, 27, 28, 29, 30, 31, 32, /* 60 .. 67 */
                                      33, 34, 35, 36, 37, 38, 39, 40, /* 68 .. 6F */
                                      41, 42, 43, 44, 45, 46, 47, 48, /* 70 .. 77 */
                                      49, 50, 51, -1, -1, -1, -1, -1 }; /* 78 .. 7F */

    if (((output_size * 4) / 3) < length)  /* Make space for remaining BYTE not fully encoded */
    {
        output_size += 1;
    }

    EPGE_DBG(("APPBASE_Base64Decode: length[%d] output_size[%d]", length, output_size));

    rc = (BYTE *) APIMalloc(output_size);
    if ((NULL == output) || (NULL == rc))
    {
        return;
    }

    for (loop_idx = 0; loop_idx < length; loop_idx++)
    {
        index = (BYTE) input[loop_idx];
        if ((index >= 40) && (index < 128))
        {
            decoded_val = base64_decode[index - 40];
            EPGE_DBG(("APPBASE_Base64Decode: index[%d] decoded_val[%d]", index, decoded_val));
            if (decoded_val >= 0)     /* An invalid bytes are ignored */
            {
                switch (opb)
                {
                    case 0:      /* No bits valid in output buffer, keep all 6 */
                    op = (BYTE)(decoded_val << 2);
                    opb = 6;
                    break;

                    case 2:      /* 2 bits valid in output buffer, use all 6 new bits to form output byte */
                    rc[ptr++] = (BYTE)(op | decoded_val);
                    op = 0;
                    opb = 0;
                    break;

                    case 4:      /* 4 bits valid in output buffer, use 4 MSB's of input to generate output byte, keep last 2 bits */
                    rc[ptr++] = (BYTE)(op | (decoded_val >> 2));
                    op = (BYTE)((decoded_val & 0x03) << 6);
                    opb = 2;
                    break;

                    case 6:      /* 6 bits valid in output buffer, use 2 MSB's of input to generate output byte, keep remaining 4 bits */
                    rc[ptr++] = (BYTE)(op | (decoded_val >> 4));
                    op = (BYTE)((decoded_val & 0x0F) << 4);
                    opb = 4;
                    break;

                    default:
                    break;
                }
            }
/********base64***decode*****starts********/
            else
            {
                extra_bytes_len++;
                EPGE_DBG(("APPBASE_Base64Decode: extra_bytes_len[%d]", extra_bytes_len));
            }

/********base64***decode******ends********/
        }
    }

    /* Finish any remaining partial byte by appending 0's from LSB */

    switch (opb)
    {
        case 0:          /* No outstanding bits of data */
            break;
        case 2:          /* Need 6 Zero-bits to finish */
            rc[ptr++] = (BYTE)(op << 6);
            break;
        case 4:
            rc[ptr++] = (BYTE)(op << 4);
            break;
        case 6:
            rc[ptr++] = (BYTE)(op << 2);
            break;
        default:
            break;
    }

/********base64***decode*****starts********/
    if (extra_bytes_len != 0)
    {
        *decoded_size = output_size - extra_bytes_len;
        EPGE_DBG(("APPBASE_Base64Decode: output_size-extra_bytes_len[%d] "
            "decoded_size[%d]", (output_size - extra_bytes_len), *decoded_size));
    }
    else
    {
        *decoded_size = output_size;
        EPGE_DBG(("APPBASE_Base64Decode: output_size = %d, decoded_size = %d", output_size, *decoded_size));
    }

    memcpy(output, rc, *decoded_size);
/********base64***decode******ends********/

    APIFree(rc);
}

/* Reference : code\xutils\src\b64_enc_dec.c */
void APPBASE_TextToBase64Encode(_in_ const UBYTE *src, _in_ USHORT src_length,
                                        _out_ BYTE *dest, _out_ USHORT *dest_length)
{
    /*             3->4 encoding               *
     *  ((char) 3*8bits -> (char) 4*6bits)     *
     *         No padding is done              */
    BYTE input[3] = {'\0'};
    BYTE output[4]= {'\0'};
    int loop_i=0;
    int local_src_len = (int) src_length;
    int local_dest_len = 0;
    BYTE *iter = NULL;

    if(src && src_length && dest)
    {
        iter = (BYTE *)src;

        while (2 < local_src_len)
        {
            input[0] = (*iter++);
            input[1] = (*iter++);
            input[2] = (*iter++);
            local_src_len -= 3;

            output[0] = input[0] >> 2;
            output[1] = (BYTE)((input[0] & 0x03) << 4) | (BYTE)(input[1] >> 4);
            output[2] = (BYTE)((input[1] & 0x0f) << 2) | (BYTE)(input[2] >> 6);
            output[3] = input[2] & 0x3f;

            dest [(local_dest_len)++]= f_app_base64_mapping[output[0]];
            dest [(local_dest_len)++]= f_app_base64_mapping[output[1]];
            dest [(local_dest_len)++]= f_app_base64_mapping[output[2]];
            dest [(local_dest_len)++]= f_app_base64_mapping[output[3]];
        }

       /* take care of the last two bytes */
       if (0 != local_src_len)
       {
           /* Get what's left.*/
           input[0] = input[1] = input[2] = '\0';
           for (loop_i=0; loop_i < local_src_len; loop_i++)
           {
               input[loop_i] = (*iter++);
           }

           output[0] = input[0] >> 2;
           output[1] = (BYTE)((input[0] & 0x03) << 4) | (BYTE)(input[1] >> 4);
           output[2] = (BYTE)((input[1] & 0x0f) << 2) | (BYTE)(input[2] >> 6);

           dest [(local_dest_len)++]= f_app_base64_mapping[output[0]];
           dest [(local_dest_len)++]= f_app_base64_mapping[output[1]];
           if (local_src_len != 1)
           {
               dest [(local_dest_len)++]= f_app_base64_mapping[output[2]];
           }
        }
        *dest_length = (USHORT) local_dest_len;
    }
}

/* Reference : https://codereview.stackexchange.com/questions/227690/convert-a-hex-string-to-base64 */
void APPBASE_HexaToBase64Encode(_in_ const UBYTE *src,
                                   _out_ UBYTE *dest, _out_ USHORT *dest_length)
{
    BASE64_BYTE_STRING bytes = {0, NULL};

    if(src && dest)
    {
        if (!ConvertFromHexaToByteArray(src, &bytes)) {
            return ;
        }

        ConvertByteArrayToBase64(bytes, dest, dest_length);
        APIFree(bytes.base64_str_ptr);
        bytes.base64_str_ptr = NULL;
    }
    return ;
}

STATUS APPBASE_OFSOpen(_in_ const UBYTE *file_path, _out_ ULONG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode)
{
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("APPBASE_OFSOpen"));

    if ((file_path != NULL) && (objtag != NULL) && (file_size != NULL) && (file_open_mode!= NULL))
    {
        status = APIOfsObjectOpen(file_path, file_open_mode, *file_size, objtag);

        EPGE_DBG(("APPBASE_OFSOpen : APIOfsObjectOpen : file_name[%s] status[%d] objtag[0x%x] open_mode[%s] \n",
                                    file_path, status, *objtag, file_open_mode));
        if (status == OK)
        {
            status = APIOfsGetObjectAttributes((UBYTE *)file_path, &attributes);
            if (status == OK)
            {
                *file_size = attributes.object_size.data[0];
            }
            else
            {
                EPGE_ERROR_DBG(("APPBASE_OFSOpen : APIOfsGetObjectAttributes : size[0x%x] status[%d]",
                                    attributes.object_size.data[0], status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("APPBASE_OFSOpen : File Open Failed"));
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        EPGE_ERROR_DBG(("APPBASE_OFSOpen : Invalid Input Params "));
    }

    EPGE_DBG(("APPBASE_OFSOpen : status[%d] file_size[0x%x]", status, *file_size));
    EPGE_EXIT_DBG(("APPBASE_OFSOpen"));
    return status;
}

STATUS APPBASE_OFSOpenSync(_in_ const UBYTE *file_path, _out_ ULONG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode, _in_out_ UBYTE **data)
{
    STATUS status = ERROR;

    if ((file_path != NULL) && (objtag != NULL) && (file_size != NULL) && (file_open_mode!= NULL))
    {
        status  = APIOfsObjectOpenSync(file_path, file_open_mode, data, file_size, objtag);
    }

    return status;
}

STATUS APPBASE_OFSRead(_in_ ULONG objtag, _out_ UBYTE *file_data, _in_out_ ULONG *file_size)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("APPBASE_OFSRead"));

    if((file_data != NULL) && (file_size != NULL))
    {
        status = APIOfsObjectReadData(objtag, file_data, *file_size, TRUE, file_size);
        if(status != OK)
        {
            EPGE_ERROR_DBG(("APPBASE_OFSRead : APIOfsObjectReadData : objtag[0x%x] file_size[0x%x] status[%d]",
                objtag, *file_size, status));
        }
    }
    else
    {
        EPGE_ERROR_DBG((" APPBASE_OFSRead : Invalid Input Params "));
    }

    EPGE_DBG(("APPBASE_OFSRead : status = [%d]",status));
    EPGE_EXIT_DBG(("APPBASE_OFSRead"));
    return status;
}

STATUS APPBASE_OFSClose(_in_ ULONG objtag)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("APPBASE_OFSClose"));

    status = APIOfsObjectClose(objtag);
    if (OK != status)
    {
        EPGE_ERROR_DBG((" APPBASE_OFSClose : APIOfsObjectClose Failed objtag[0x%x] status[%d]", objtag, status));
    }

    EPGE_DBG(("APPBASE_OFSClose : objtag[0x%x] status[%d] status[%d]",objtag, status, status));
    EPGE_EXIT_DBG(("APPBASE_OFSClose"));
    return status;
}


STATUS APPBASE_OFSWrite(_in_ ULONG objtag, _in_ const UBYTE *file_data, _in_ ULONG file_size)
{
    STATUS status = ERROR;
    STATUS ofs_status = ERROR;
    ULONG bytes_written = 0;
    EPGE_ENTRY_DBG(("APPBASE_OFSWrite"));

    if ((file_size > 0) && (file_data != NULL))
    {
        ofs_status = APIOfsObjectWriteData(objtag, file_data, file_size, TRUE, &bytes_written);
        EPGE_DBG(("APPBASE_OFSWrite : APIOfsObjectWriteData : objtag[0x%x] file_size[0x%x] bytes_written[0x%x] ofs_status[%d]",
                objtag, file_size, bytes_written, ofs_status));

        if(ofs_status == OK)
        {
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG((" APPBASE_OFSWrite : APIOfsObjectWrite failed ofs_status[%d]",ofs_status));
        }
    }
    else
    {
       EPGE_ERROR_DBG((" APPBASE_OFSWrite : Invalid Input Params "));
    }

    EPGE_DBG(("APPBASE_OFSWrite : status = [%d]",status));
    EPGE_EXIT_DBG(("APPBASE_OFSWrite"));
    return status;
}


STATUS APPBASE_OFSDelete(_in_ const UBYTE *file_name)
{
    STATUS status = ERROR;
    STATUS ofs_status = ERROR;
    EPGE_ENTRY_DBG(("APPBASE_OFSDelete"));

    if (file_name != NULL)
    {
        ofs_status = APIOfsObjectRemove(file_name);
        if (ofs_status == OK)
        {
            status = OK;
        }
        else
        {
             EPGE_ERROR_DBG((" APPBASE_OFSDelete : APIOfsObjectRemove failed ofs_status[%d]",ofs_status));
        }
    }
    else
    {
         EPGE_ERROR_DBG((" APPBASE_OFSDelete : Invalid File Name"));
    }

     EPGE_DBG(("APPBASE_OFSDelete : status = [%d]",status));
    EPGE_EXIT_DBG(("APPBASE_OFSDelete"));
    return status;
}

STATUS APPBASE_Malloc(ULONG size, void **ptr)
{
    STATUS status = ERROR;

    if((size > 0) && (ptr != NULL))
    {

        *ptr = APIMalloc(size);


        if(*ptr != NULL)
        {
            APPBASE_MemSet(*ptr,0x0,size);
            status = OK;
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("APPBASE_Malloc : Allocation failure size[0x%x]", size));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("APPBASE_Malloc : Invalid Argurment size[0x%x]", size));
    }

    return status;
}

STATUS APPBASE_Free(void **ptr)
{
    if((ptr != NULL) && (*ptr != NULL))
    {

    APIFree(*ptr);


    *ptr = NULL;
}

    return OK;
}

STATUS APPBASE_MemSet(void *ptr, ULONG value, ULONG size)
{
    STATUS  status  = ERROR;

    if(ptr != NULL)
    {
        memset(ptr,value,size);
        status = OK;
    }

    return status;
}

STATUS APPBASE_MemCpy(void *dest, const void *src, ULONG length)
{
    STATUS  status  = ERROR;

    if((dest != NULL) && (src != NULL))
    {
        memcpy(dest,src,length);
        status = OK;
    }

    return status;
}

void APPBASE_GetShortFromByteArray(UBYTE *data, USHORT *value)
{
    USHORT tmp16;

    APPBASE_MemCpy(value,data,sizeof(USHORT));
    tmp16 = *value;

#ifndef CPU_BIG_ENDIAN
    ((UBYTE *)value)[1] = ((UBYTE *)&tmp16)[0];
    ((UBYTE *)value)[0] = ((UBYTE *)&tmp16)[1];
#endif

}

void APPBASE_GetLongFromByteArray(UBYTE *data, ULONG *value)
{
    ULONG tmp32;

    APPBASE_MemCpy(value,data,sizeof(ULONG));
    tmp32 = *value;

#ifndef CPU_BIG_ENDIAN
    ((UBYTE *)value)[3] = ((UBYTE *)&tmp32)[0];
    ((UBYTE *)value)[2] = ((UBYTE *)&tmp32)[1];
    ((UBYTE *)value)[1] = ((UBYTE *)&tmp32)[2];
    ((UBYTE *)value)[0] = ((UBYTE *)&tmp32)[3];
#endif
}

ULONG APPBASE_ConvertStringToInt(UBYTE *temp,UBYTE pos,UBYTE n, UBYTE base)
{
     UBYTE result[255] = {0};
     ULONG out = 0;
     UBYTE* end;

     if(n < 255)
     {
         APPBASE_MemCpy(result, temp+pos, n);
         out = strtol((const char*)result, (char **)&end, base);
     }

     return out;
 }
