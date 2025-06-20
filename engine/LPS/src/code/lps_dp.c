/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_dp.c
 *  \brief LPS dp SERVICE
 *
 *  This module is responsible for providing the services of xcatalog to clients
 *
 *  \see lps_dp.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include <string.h>

#include "type.h"
#include "device.h"
#include "time.h"

#include "xtv1_037.h"
#include "xsignup.h"

#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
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

#include "system_common.h"
#include "db_client_api.h"
#include "dp_db_planner.h"

/* internal module headers */
#include "xwrap_ctlg.h"
#include "xwrap_setup.h"
#include "lpsapi_init.h"
#include "lpsapi_xsetup.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lpsapi_rcm.h"
#include "lpsapi_event.h"
#include "lpsapi_series.h"
#include "lpsapi_corestubs.h"
#include "lpsapi_util.h"

#include "lps_util.h"
#include "lps_init.h"
#include "lps_event.h"
#include "lps_manrec.h"
#include "lps_dp_xctlgser.h"
#include "lps_book.h"
#include "lps_service.h"
#include "lps_dvbeim.h"
#include "lps_config.h"
#include "lps_debug.h"
#include "lps_signup.h"

#include "dvr_ctlg.h"
#include "dvr_setup.h"

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#include "pscadapterinterface.h"
#include "p37_ctlg.h"
#endif

#include "dp_api.h"
#include "db_util.h"
#include "pvr_db.h"
#include "lps_dp.h"
#include "lps_dp_book.h"
#include "service_api.h"

#ifdef ENABLE_SEK_KR_CONVERSION
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

#ifdef ENABLE_FORM_TBR_TITLE_IN_MW
#include "systemtime.h"
#include "lpsapi_manrec.h"
#endif

#define MAX_ALLOWED_REMINDERS ( EPGE_NV_NUM_ALLOWED_BOOKINGS )
#define TIME_DIFF_MAX (0x7FFFFFFF)

#ifdef ENABLE_FORM_TBR_TITLE_IN_MW

#define NUM_OF_MONTHS_IN_CALENDAR       12
#define NUM_OF_DAYS_PER_WEEK            7

#define TBR_NAME_SUBSTRING_WEEKLY       "Weekly"
#define TBR_NAME_SUBSTRING_WEEKDAYS     "WeekDays"
#define TBR_NAME_SUBSTRING_DAILY        "Daily"

static const char * const tbr_month[] =
    { "Jan", "Feb", "Mar", "Apr","May", "Jun", "Jul", "Aug","Sep", "Oct", "Nov", "Dec" };
#endif

/*******************************************************************************
*                               Defines                                       *
******************************************************************************/

/* XTV Event Generic buffers (Title, Synposis, etc) */
#define EPGE_LOCAL_XTV_BUFFER_SIZE 512

/* encryptdecrypt buffer size should be multiple of 16 */
#define CASM_SIZE_ALIGNMENT     (16)

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
*                            Static Variables                                 *
******************************************************************************/

static XUCHAR f_xtv_str_buffer[EPGE_LOCAL_XTV_BUFFER_SIZE];

/*******************************************************************************
*                            Extern Variables                                 *
******************************************************************************/
//Check
/* Remind Notify list */
extern XTV_EVENT_REMIND_NOTIFY_INFO f_remind_notify_programs[MAX_ALLOWED_REMINDERS];

extern UBYTE    fReminded;
extern USHORT   fPendingReminders;
extern USHORT   fNextRemEventSlotNumber;
extern UBYTE    f_rem_list_created;

/*******************************************************************************
*                        Local Function Prototypes                            *
******************************************************************************/

static XSTATUS MakeXTVEventFinalExpirationDate(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventAutoDeleteProperty(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakePDLEventProgressivePlaybackOption(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventCopyProperty(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventBookingPriority(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventDiskStorageType(_in_ XTV_BOOKING_STATUS booking_status,
                                          _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventDiskPartitionType(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventDVBServiceType( _in_ DVB_SERVICE_INFO *service_info,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventServiceType(    _in_ DVB_SERVICE_INFO *service_info,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventResolutionType( _in_ DVB_SERVICE_INFO *service_info,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventServiceChannelNumber(_in_ DVB_SERVICE_INFO *service_info,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);
static XSTATUS MakeXTVEventServiceName(   _in_ EXTENDED_DVB_SERVICE_INFO *ext_service_info,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index);

static XSTATUS LPSDP_MakeXTVEventPPVGracePeriod(
                            _in_        XUSHORT             event_booking_type,
                            _in_        PPV_TYPE            ppv_type,
                            _in_out_    DBP_CONTENT_ELEMENT *update_content
                           );

static XSTATUS MakeXTVEventCaServiceData(
                        _in_        ULONG               acount_slot_id,
                        _in_        ULONG               ca_service_id,
                        _in_out_    UBYTE               *ca_service_data,
                        _in_out_    DBP_CONTENT_ELEMENT *update_content
                       );

static XSTATUS MakeXTVEventOPPVData(
                        _in_        LPS_BOOKING_PURCHASE_INFO   *ppv_data,
                        _in_out_    DBP_CONTENT_ELEMENT         *update_content,
                        _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc);

static XSTATUS MakeXTVEventIPPVData(
                        _in_        LPS_BOOKING_PURCHASE_INFO   *ppv_data,
                        _in_        XUSHORT                     event_booking_type,
                        _in_out_    UBYTE                       *ca_service_data,
                        _in_out_    DBP_CONTENT_ELEMENT         *update_content
                       );
/* Check whether the reminder event is valid */
static BOOLEAN IsValidReminderEvent(_in_ ULONG xtv_prog_id);

/*******************************************************************************
*                  Public Function Definitions                                *
******************************************************************************/

/* Get the Scheduler Event start time from the program handler */
XSTATUS LPSDP_GetXTVEventStartTime(_in_ ULONG program_id, _out_ XULONG *start_time)
{
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_EVENT_START_TIME;
    return LPS_API_DPGetCacheProperty(program_id,
                                        (ULONG *)&pvr_prop_list, start_time, 1);
}

XSTATUS
    LPSDP_GetXTVEventReminderShownProp(_in_ ULONG program_id, _out_ XULONG *val)
{
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_IS_REMINDER_SHOWN;
    return LPS_API_DPGetCacheProperty(program_id,
                                        (ULONG *)&pvr_prop_list, val, 1);
}

XSTATUS LPSDP_StopXTVEventRecording(_in_ LOCATOR *xtv_locator,
                                                        _in_ XULONG stop_reason)
{
    XSTATUS xstatus                  = XSTATUS_ERROR;
    SYSTEM_STATUS status             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY update_prop = INITIALIZE_DBP_CONTENT_PROPERTY;

    xstatus = XPVR_StopCurrentRecording(xtv_locator->loc.xtv_prog_id);

    if ((xstatus == XSTATUS_OK) && (stop_reason == XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_CONFLICT))
    {
        update_prop.pvr_property_id = EMD_PLANNER_PROP_RECORD_REASON;
        update_prop.property_value.integer_value = E_XREC_WARN_REASON_CONFLICT;

        status = DBP_SetValueForProgID(xtv_locator->loc.xtv_prog_id, &update_prop);
    }

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

XSTATUS LPSDP_CancelXTVEvent(_in_ LOCATOR *xtv_locator,
                                                 _in_ XULONG stop_reason)
{
    XSTATUS xstatus                  = XSTATUS_ERROR;
    SYSTEM_STATUS status             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY update_prop = INITIALIZE_DBP_CONTENT_PROPERTY;

    xstatus = LPSDP_StopXTVEventRecording(xtv_locator, stop_reason);
    if (xstatus == XSTATUS_OK)
    {
        update_prop.pvr_property_id = EMD_PLANNER_PROP_IS_CANCELLED;
        update_prop.property_value.integer_value = XTRUE;

        status = DBP_SetValueForProgID(xtv_locator->loc.xtv_prog_id,
                                        &update_prop);
    }

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

XSTATUS LPSDP_GetXTVEventBookingType(_in_  ULONG program_id,
                                    _out_ XULONG *booking_type)
{
#define NUM_PROPS_EVENT_BOOKNG_TYPE (7)
    XSTATUS xstatus             = XSTATUS_ERROR;
    XBOOL is_remind             = XFALSE;
    XBOOL is_record             = XFALSE;
    XBOOL is_manual             = XFALSE;
    XULONG xbooking_type        = F_XBOOKING_TYPE_UNDEF;
    XBOOL is_download           = XFALSE;
    XBOOL is_auto_tune          = XFALSE;
    ULONG result_list[NUM_PROPS_EVENT_BOOKNG_TYPE]     = {0};
    ULONG pvr_prop_list[NUM_PROPS_EVENT_BOOKNG_TYPE]   = {
                                                               EMD_PLANNER_PROP_STRATEGY_RECORD,
                                                               EMD_PLANNER_PROP_BOOKING_TYPE,
                                                               EMD_PLANNER_PROP_STRATEGY_REMIND,
                                                               EMD_PLANNER_PROP_IS_MANUAL_RECORD,
                                                               EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
                                                               EMD_PLANNER_PROP_IS_AUTO_TUNE,
                                                               EMD_PLANNER_PROP_PROGRAMID
                                                               };

    if(NULL != booking_type)
    {
        xstatus = LPS_API_DPGetCacheProperty(program_id, &pvr_prop_list,
            &result_list, NUM_PROPS_EVENT_BOOKNG_TYPE);

        if ((XSTATUS_OK == xstatus) && (DBP_INVALID_PROGRAM_ID != result_list[NUM_PROPS_EVENT_BOOKNG_TYPE - 1]))
        {
            is_record = (XBOOL) result_list[0];
            xbooking_type = (XULONG) result_list[1];
            is_remind = (XBOOL) result_list[2];
            is_manual = (XBOOL) result_list[3];
            is_download = (XBOOL) result_list[4];
            is_auto_tune = (XBOOL) result_list[5];

            *booking_type = LPS_API_UTIL_GetXTVEventBookingTypeFromParams(xbooking_type, is_remind,
                     is_record, is_manual, is_download, is_auto_tune);
        }
        else
        {
            xstatus = XSTATUS_ERROR;
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSDP_GetXTVEventBookingType: ",
            "Invalid Program ID"));
        }
    }
    return xstatus;
}

XSTATUS LPSDP_GetFirstValidReminder(_out_ XULONG *program_id)
{
    SYSTEM_STATUS           status               = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST     content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT      content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP        pvr_prop_id = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    ULONG l_index = 0;
    UBYTE where[256] = {0};
    BOOLEAN is_valid = TRUE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPSDP_GetFirstValidReminder",
                    "Entry"));

    if(NULL != program_id)
    {
        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Add where condition... */
        PVRDB_AddInt(where, EMD_PLANNER_PROP_STRATEGY_REMIND, XTRUE, SQL_AND);
        PVRDB_AddInt(where, EMD_PLANNER_PROP_IS_REMINDER_SHOWN, XFALSE,SQL_AND);
        PVRDB_AddInt(where, EMD_PLANNER_PROP_TEMP_BOOKED, XFALSE,SQL_AND);
        PVRDB_AddInt(where, EMD_PLANNER_PROP_IS_DELETED, XFALSE,NULL);
        l_index = strlen((char *)where);

        /* Add sorting criteria */
        l_index += snprintf((char *)&where[l_index],
                            (sizeof(where) - l_index),
                            " order by %s",
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME));

        /* Initialize the filter properties */
        content_request.filter_str = &where[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.integer_value = program_id;
        content_result.content_res_props = &ppvr_result_prop;

        /* Find the Review Buffer status by providing Locator and Start time */
        status = DBP_GetContent(&content_request, &content_result);

        is_valid = IsValidReminderEvent(*program_id);
        if(is_valid != TRUE)
        {
            *program_id = DBP_INVALID_PROGRAM_ID;
        }
        LPS_MSG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "LPSDP_GetFirstValidReminder",
                        " :prog_id[%d] is_valid[%d]", *program_id, is_valid));
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "LPSDP_GetFirstValidReminder",
                   "status = %u", status));

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

XSTATUS LPSDP_GetFirstExpiredEvent(_out_ XULONG *program_id)
{
    SYSTEM_STATUS           status               = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST     content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT      content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP        pvr_prop_id = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    ULONG l_index = 0;
    UBYTE where[256] = {0};
    ULONG current_ansi_time = 0;
    NDS_TIME curr_time = {0};

    if(NULL != program_id)
    {
        /* Query for the reminder event that is going to get expired first */
        /* Retrieve the entry */
        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Add where condition... */
        PVRDB_AddInt(where, EMD_PLANNER_PROP_STRATEGY_REMIND, XTRUE, SQL_AND);
        PVRDB_AddInt(where, EMD_PLANNER_PROP_TEMP_BOOKED, XFALSE, SQL_AND);
        PVRDB_AddInt(where, EMD_PLANNER_PROP_IS_DELETED, XFALSE, "");

        l_index = strlen((char *)where);
        APIGetUtcNdsCurrentTime(&curr_time);
        APINdsTimeToAnsiTimeType(&curr_time,&current_ansi_time);

        /* Add sorting criteria */
        l_index += snprintf((char *)&where[l_index], (sizeof(where) - l_index),
                            " order by %s+(%s/1000),%s limit 1",
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME),
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_DURATION),
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME));

        /* Initialize the filter properties */
        content_request.filter_str = &where[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.integer_value = program_id;
        content_result.content_res_props = &ppvr_result_prop;
        /* Find the Review Buffer status by providing Locator and Start time */
        status = DBP_GetContent(&content_request, &content_result);
    }

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

XSTATUS LPSDP_GetExpiredReminderEvent(_out_ XULONG *program_id)
{
    SYSTEM_STATUS           status               = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST     content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT      content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP        pvr_prop_id = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    ULONG l_index = 0;
    UBYTE where[256] = {0};
    ULONG current_ansi_time = 0;
    NDS_TIME curr_time = {0};

    if(NULL != program_id)
    {
        /* Query for the reminder event that is already expired */
        /* Check if ( start time + (duration/1000)  )< current time */
        /* Retrieve the entry */

        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Add where condition... */
        PVRDB_AddInt(where, EMD_PLANNER_PROP_STRATEGY_REMIND, XTRUE, SQL_AND);

        l_index = strlen((char *)where);
        APIGetUtcNdsCurrentTime(&curr_time);
        APINdsTimeToAnsiTimeType(&curr_time,&current_ansi_time);
        l_index += snprintf((char *)&where[l_index], (sizeof(where)- l_index), "(%s + (%s/1000)) <%ld",
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME),
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_DURATION),
                            current_ansi_time);

        /* Add sorting criteria */
        l_index += snprintf((char *)&where[l_index], (sizeof(where)- l_index), " order by %s limit 1",
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME));

        /* Initialize the filter properties */
        content_request.filter_str = &where[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.integer_value = program_id;
        content_result.content_res_props = &ppvr_result_prop;
        /* Find the Review Buffer status by providing Locator and Start time */
        status = DBP_GetContent(&content_request, &content_result);
    }

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

/******************************************************************************
 *  Function Name : LPSDP_GetXTVEventReviewBufferInfoByProgId
 *****************************************************************************/
 /*!
 *  \brief          Get ReviewBuffer information by program id.
 *
 *  \param          program_id - Program id to delete content.
 *                  rb_event - out param to idicates whether it is RB or Not.
 *
 *  \return         XSTATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/

XSTATUS
    LPSDP_GetXTVEventReviewBufferInfoByProgId(ULONG _in_ program_id,
                                                        _out_ XBOOL *rb_event)
{
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_IS_REVIEW_BUFFER;
    ULONG is_rb = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPS_API_DPGetCacheProperty(program_id,
                                        (ULONG *)&pvr_prop_list, &is_rb, 1);

    if (XSTATUS_OK == xstatus)
        *rb_event = is_rb;

    return xstatus;
}


XSTATUS
    LPSDP_GetXTVEventReviewBufferInfo(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                      _out_ XBOOL *rb_event)
{
    ULONG                   program_id = 0;
    XSTATUS                 xstatus = XSTATUS_ERROR;

    /* Time will not be available in RB */
    xstatus = LPSDP_GetXTVEventProgramIDFromLoc(prog_event_loc,
                                                 FALSE,
                                                 &program_id);
    if(XSTATUS_OK == xstatus)
    {
        xstatus = LPSDP_GetXTVEventReviewBufferInfoByProgId(program_id,rb_event);
    }
    return xstatus;
}

XSTATUS LPSDP_GetOnlyShowableProgramIDFromLoc(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                               _in_ BOOLEAN use_start_time,
                                               _out_ ULONG *program_id)
{
    XSTATUS         xstatus = XSTATUS_ERROR;
    XBOOL           valid_event_id = XFALSE;
    DVB_EVENT_REF   event_ref = {0};

    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id = EMD_PLANNER_PROP_PROGRAMID;
    DBP_CONTENT_PROPERTY        ppvr_property[4] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;

    if ((NULL != program_id) && (NULL != prog_event_loc))
    {
        APIXLocatorEventRead(&prog_event_loc->xtv_event_locator, &valid_event_id, &event_ref);

        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        content_request.content_req_prop.prop_id_list = (ULONG *)(&pvr_prop_id);

        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];

        DBP_UPDATE_PRIV_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_EVENT_REF, &event_ref, sizeof(DVB_EVENT_REF),
            content_request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_IS_DELETED, FALSE,
            content_request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_IS_SHOW, TRUE,
            content_request.filter_content.num_of_properties);

        if (TRUE == use_start_time)
        {
            DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
                EMD_PLANNER_PROP_EVENT_START_TIME, prog_event_loc->xtv_event_start_time.time,
                content_request.filter_content.num_of_properties);
        }

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.integer_value = program_id;
        content_result.content_res_props = &ppvr_result_prop;

        /* Find the Program ID by providing Locator and Start time */
        DBP_GetContent(&content_request, &content_result);

        if (DBP_INVALID_PROGRAM_ID == *program_id)
        {
            xstatus = XCATALOG_WARN_DIDNT_FIND_BY_REF;
        }
        else
        {
            xstatus = XSTATUS_OK;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSDP_GetOnlyShowableProgramIDFromLoc ",
        "xstatus[%d] warn comparison[%d] program_id[%d]", xstatus,
        XCATALOG_WARN_DIDNT_FIND_BY_REF, *program_id));
    return xstatus;
}

XSTATUS LPSDP_GetXTVEventProgramIDFromLoc(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                       _in_ BOOLEAN use_start_time,
                                       _out_ ULONG *program_id)
{
    XSTATUS         xstatus = XSTATUS_ERROR;
    XBOOL           valid_event_id = XFALSE;
    DVB_EVENT_REF   event_ref = {0};

    if (program_id)
    {
        APIXLocatorEventRead(&prog_event_loc->xtv_event_locator, &valid_event_id, &event_ref);
        xstatus = LPSDP_GetXTVEventProgramIDFromEventRef(&event_ref,
                                               prog_event_loc->xtv_event_start_time,
                                               use_start_time,
                                               program_id);
        if (DBP_INVALID_PROGRAM_ID == *program_id)
        {
            xstatus = XCATALOG_WARN_DIDNT_FIND_BY_REF;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSDP_GetXTVEventProgramIDFromLoc ",
        "xstatus[%d] warn comparison[%d] program_id[%d]", xstatus,
        XCATALOG_WARN_DIDNT_FIND_BY_REF, *program_id));
    return xstatus;
}

XSTATUS LPSDP_GetXTVEventProgramIDFromEventRef(_in_ DVB_EVENT_REF *event_ref,
                                       _in_ XTIME time_val,
                                       _in_ BOOLEAN use_start_time,
                                       _out_ ULONG *program_id)
{
    XSTATUS         xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    BOOLEAN         is_rb = FALSE;

    if (program_id)
    {
        *program_id = DBP_INVALID_PROGRAM_ID;
        /* This function should be removed and rather DBP_GetContent to be used */
        status = DBP_GetProgramIDFromEventRef(event_ref,
                                                time_val.time,
                                                use_start_time,
                                                program_id,
                                                &is_rb);
        xstatus = SYSTEM_STATUS_TO_XSTATUS(status);
        if (DBP_INVALID_PROGRAM_ID == *program_id)
        {
            xstatus = XCATALOG_WARN_DIDNT_FIND_BY_REF;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSDP_GetXTVEventProgramIDFromEventRef ",
        "xstatus[%d] warn comparison[%d] program_id[%d]", xstatus,
        XCATALOG_WARN_DIDNT_FIND_BY_REF, *program_id));
    return xstatus;
}

/*************************************************************************************/
/****************************** Public Functions ******************************************/
/* Below Function will get the XTV service Type from DBV service TYPE */

XSTATUS LPSDP_MakeXTVBookingProperties(_in_  ULONG program_id,
                                        _in_ XTV_BOOKING_STATUS booking_status,
                                        _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                        _out_ DBP_CONTENT_ELEMENT *update_content,
                                        _in_ UBYTE *ca_service_data,
                                        _in_ LOCATOR *event_loc,
                                        _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc)
{
    XSTATUS xstatus = XSTATUS_OK;
    DBP_CONTENT_PROPERTY *update_prop = NULL;
    ULONG *prop_index = NULL;
    LPS_BOOKING_PURCHASE_INFO   *purchase_info = NULL;
    ULONG expiry_dates_types = 0;
    BOOLEAN setFED = TRUE;

    update_prop = update_content->content_property;
    prop_index = &update_content->num_of_properties;

    MakeXTVEventDiskPartitionType(booking_option,
                                    update_prop,
                                    prop_index);

    MakeXTVEventDiskStorageType(booking_status,
                                    booking_option,
                                    update_prop,
                                    prop_index);

    MakeXTVEventBookingPriority(booking_option,
                                    update_prop,
                                    prop_index);

    LPSDP_MakeXTVEventBookingType(program_id, (XTV_BOOKING_TYPE)booking_option->event_booking_type,
                                    update_prop,
                                    prop_index);

    MakeXTVEventCopyProperty(booking_option,
                                    update_prop,
                                    prop_index);

    MakePDLEventProgressivePlaybackOption(
                                    booking_option,
                                    update_prop,
                                    prop_index);

    MakeXTVEventAutoDeleteProperty( booking_option,
                                    update_prop,
                                    prop_index);

    /*
     * Set the Final Expiration date(FED).
     * Currently FED is used for subscription based PDL assets.
     * For other events it is zero.
     */
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_MakeXTVBookingProperties: ",
                "loc_type = %u FED = %u", event_loc->loc_type, booking_option->event_final_expiray_date));

    xstatus = CLIENT_GetLinearEventsExpiryDateTypesSupported(&expiry_dates_types);
    if((xstatus == OK) && (expiry_dates_types & CA_EXPIRY_DATE_TYPE_FED) && (event_loc != NULL))
    {
        /*
         * Suppose, if some projects have requirement to set FED even for linear events,
         * and if the current ongoing events saved from RB, then need to avoid setting zero FED here.
         * Because proper FED value would have set in HandleCAStatus_CA_EVENT_PURCHASE_STATUS flow.
         */
        if(event_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
            setFED = FALSE;
        }
    }

    if (setFED)
    {
        MakeXTVEventFinalExpirationDate(booking_option,
                                        update_prop,
                                        prop_index);
    }

    /*
     * TODO : YTI E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, PDL and
     * Set PPV and secondary property
     */
    purchase_info = &(booking_option->event_ppv_data);
    if(PPV_TYPE_UNKNOWN != purchase_info->ppv_type)
    {
        xstatus = LPSDP_MakeXTVEventPPVData(purchase_info,
                                            booking_option->event_booking_type,
                                            ca_service_data,
                                            update_content,
                                            prog_event_loc);
    }

    return xstatus;
}


XSTATUS LPSDP_MakeXTVEventBookingType(_in_ ULONG prog_id,
                                        _in_ XTV_BOOKING_TYPE booking_type,
                                        _out_ DBP_CONTENT_PROPERTY *update_prop,
                                        _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG is_remind = FALSE;
    ULONG is_record = FALSE;
    ULONG is_man_rec = FALSE;
    ULONG is_auto_tune = FALSE;
    ULONG indx = *prop_index;
    ULONG xbooking_type = F_XBOOKING_TYPE_UNDEF;
    ULONG result_list[STRATEGY_CHANGE_NO_OF_UPDATE_PROP] = {0};
    EMD_PLANNER_PROP pvr_prop_list[] =  {
                                            EMD_PLANNER_PROP_STRATEGY_RECORD,
                                            EMD_PLANNER_PROP_STRATEGY_REMIND,
                                            EMD_PLANNER_PROP_IS_MANUAL_RECORD,
                                            EMD_PLANNER_PROP_BOOKING_TYPE
                                        };

    if((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND)
        ||(booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
    {
        is_remind = TRUE;
    }
    else if(booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)
    {
        is_remind = TRUE;
        is_auto_tune = TRUE;
    }
    else if( (booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD) ||
             (booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD)  ||
             (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) ||
#ifdef FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
             (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_OPERATOR_INITIATED)||
#endif //FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
             (booking_type == XTV_BOOKING_TYPE_SERIES) )
    {
        is_record = TRUE;
        if (booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD)
        {
            is_man_rec = TRUE;
        }
    }

    if (DBP_INVALID_PROGRAM_ID != prog_id)
    {
        xstatus = LPS_API_DPGetCacheProperty(prog_id, (ULONG *)&pvr_prop_list,
            (ULONG *)&result_list[0], sizeof(pvr_prop_list)/sizeof(EMD_PLANNER_PROP));
    }
    /* else { No data exist } */

    /* Avoid the duplication of setting the same value. Impact will be in catalog */
    if ((XSTATUS_OK != xstatus) || (result_list[0] != is_record))
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_RECORD, is_record, indx);
    }

    if ((XSTATUS_OK != xstatus) || (result_list[1] != is_remind))
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_REMIND, is_remind, indx);
    }

    if ((XSTATUS_OK != xstatus) || (result_list[2] != is_man_rec))
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_MANUAL_RECORD, is_man_rec, indx);
    }

    if (is_remind == TRUE)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_AUTO_TUNE, is_auto_tune, indx);
    }

    /* CQ#275003 - convert the engine booking type to XTV booking type */
    if (booking_type == XTV_BOOKING_TYPE_SERIES)
    {
        xbooking_type = (F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES);
    }
#ifdef FEATURE_REMOTE_BOOKING
    else if((booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) ||
            (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND)||
            (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
    {
        /* F_XBOOKING_TYPE_REMBOOK is supported on XTV 1.4.9.5 stream onwards. */
        xbooking_type = F_XBOOKING_TYPE_REMBOOK;
    }
#ifdef FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
    else if((booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_OPERATOR_INITIATED))
    {
        // Remote booking,initiated by operator(through EMM).
        xbooking_type = F_XBOOKING_TYPE_REMBOOK | F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED;
    }
#endif //FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
#endif /* FEATURE_REMOTE_BOOKING */
    else
    {
        xbooking_type = F_XBOOKING_TYPE_EXPLICIT;
    }

    if ((XSTATUS_OK != xstatus) || (result_list[3] != xbooking_type))
    {
         DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_BOOKING_TYPE, xbooking_type, indx);
    }

    *prop_index = indx;

    return xstatus;
}

XSTATUS LPSDP_MakeXTVBookingServiceInfoProperties(_in_ DVB_SERVICE_INFO *service_info,
                                          _in_ EXTENDED_DVB_SERVICE_INFO *ext_service_info,
                                          _in_ DBP_CONTENT_ELEMENT *update_content)
{
    XSTATUS xstatus = XSTATUS_OK;
    DBP_CONTENT_PROPERTY *update_prop = NULL;
    ULONG *prop_index = NULL;

    update_prop = update_content->content_property;
    prop_index = &update_content->num_of_properties;

    MakeXTVEventServiceName(            ext_service_info,
                                        update_prop,
                                        prop_index);

    MakeXTVEventServiceChannelNumber(   service_info,
                                        update_prop,
                                        prop_index);

    MakeXTVEventResolutionType(
                                        service_info,
                                        update_prop,
                                        prop_index);

    MakeXTVEventServiceType(
                                        service_info,
                                        update_prop,
                                        prop_index);

    MakeXTVEventDVBServiceType(
                                        service_info,
                                        update_prop,
                                        prop_index);

    return xstatus;
}

XSTATUS LPSDP_MakeXTVEventName(_in_ XUCHAR *title,
                                  _in_ XULONG length,
                                  _out_ DBP_CONTENT_PROPERTY *update_prop,
                                  _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;

    if((title != NULL) && (length > 0))
    {
        if(length > MW_MAX_EVENT_NAME)
        {
            /*The program's channel name allowed max size = #MW_MAX_EVENT_NAME in CATALOG.*/
            length = MW_MAX_EVENT_NAME;
            APIStrnCpy((UBYTE *)f_xtv_str_buffer, (const UBYTE *)title, (USHORT)length);
            memcpy(title, f_xtv_str_buffer, (USHORT)length);
        }

        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_TITLE,
            title, length, indx);
    }

    *prop_index = indx;

    return xstatus;
}

XSTATUS LPSDP_MakeXTVDefaultEventName(_in_ XUCHAR *title,
                                  _in_ XULONG length,
                                  _out_ DBP_CONTENT_PROPERTY *update_prop,
                                  _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;

    if((title != NULL) && (length > 0))
    {
        if(length > MW_MAX_EVENT_NAME)
        {
            /*Restricting to the max MW_MAX_EVENT_NAME ie current catalog size*/
            length = MW_MAX_EVENT_NAME;
            APIStrnCpy((UBYTE *)f_xtv_str_buffer, (const UBYTE *)title, (USHORT)length);
            memcpy(title, f_xtv_str_buffer, (USHORT)length);
        }
        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_DEFAULT_TITLE_NAME,
            title, length, indx);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_MakeXTVDefaultEventName: ",
            "title[%s] length[%d] prev_idx[%d] updated_idx[%d]", title, length, *prop_index, indx));
    }
    *prop_index = indx;

    return xstatus;
}

XSTATUS LPSDP_MakeXTVEventSynopsis(_in_ XUCHAR *title,
                                      _in_ XULONG length,
                                      _out_ DBP_CONTENT_PROPERTY *update_prop,
                                      _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;

    if((title != NULL) && (length > 0))
    {
        if(length > MW_MAX_EVENT_SYNOPSIS)
        {
            /*The program's channel name allowed max size = #MW_MAX_EVENT_NAME in CATALOG.*/
            length = MW_MAX_EVENT_SYNOPSIS;
            APIStrnCpy((UBYTE *)f_xtv_str_buffer, (const UBYTE *)title, (USHORT)length);
            memcpy(title, f_xtv_str_buffer, (USHORT)length);
        }

        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SYNOPSIS,
            title, length, indx);
    }

    *prop_index = indx;

    return xstatus;
}


XSTATUS LPSDP_MakeXTVExtEventDesc (_in_ XUCHAR *title,
                                      _in_ XULONG length,
                                      _out_ DBP_CONTENT_PROPERTY *update_prop,
                                      _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;

    if((title != NULL) && (length > 0))
    {
        if(length > EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN)
        {
            /*The program's channel name allowed max size = #MW_MAX_EVENT_NAME in CATALOG.*/
            length = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
        }

        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EXTENDED_INFO,
            title, length, indx);
        // check
    }

    *prop_index = indx;

    return xstatus;
}

/* Book an scheduled event */
XSTATUS LPSDP_MakeAddEvent(_in_ XTV_PROGRAM_EVENT_LOCATOR *event_program_loc,
                        _in_ XTV_BOOKING_TYPE booking_type,
                        _in_ LPS_BOOKING_PURCHASE_INFO *purchaseInf,
                        _out_ DBP_CONTENT_ELEMENT *update_content,
                        _out_ DVB_EVENT_REF *event_ref)
{
    DBP_CONTENT_PROPERTY    *update_prop = NULL;
    SYSTEM_STATUS xstatus               = XSTATUS_OK;
    ULONG           prop_index = 0;
    XBOOL valid_event_id                = XFALSE;

    update_prop = update_content->content_property;
    prop_index = update_content->num_of_properties;

    switch(booking_type)
    {
    case XTV_BOOKING_TYPE_SCHEDULE_RECORD:
    case XTV_BOOKING_TYPE_SERIES:
    case XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD:
#ifdef FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
    case XTV_BOOKING_TYPE_REMOTE_BOOK_OPERATOR_INITIATED:
#endif //FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_RECORD, XTRUE, prop_index);
        break;

    case XTV_BOOKING_TYPE_SCHEDULE_REMIND:
    case XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND:
    case XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND:
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_REMIND, XTRUE, prop_index);
        break;

    case XTV_BOOKING_TYPE_MANUAL_RECORD:
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_RECORD, XTRUE, prop_index);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_MANUAL_RECORD, XTRUE, prop_index);
        break;

    default:
        xstatus = XSTATUS_ERROR;
        break;

    }

    if (XSTATUS_OK == xstatus)
    {
        /* Check diff EMD_PLANNER_PROP_EVENT_START_TIME/EMD_PLANNER_PROP_BOOKING_START_TIME */
        APIXLocatorEventRead(&event_program_loc->xtv_event_locator, &valid_event_id, event_ref);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_MakeAddEvent: ",
            "event_ref[%u,%u,%u,%u]",
            event_ref->event_id,
            event_ref->service_id,
            event_ref->transport_stream_id,
            event_ref->original_network_id));
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EVENT_START_TIME, (event_program_loc->xtv_event_start_time.time), prop_index);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_DURATION, event_program_loc->xtv_event_duration, prop_index);
        DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EVENT_REF, event_ref, sizeof(DVB_EVENT_REF), prop_index);

        /* In case of Zapper this call will go to PSC Lite where
         * XWRAP_CATALOG_AddItem requires an extra paramenter nvram_slot_number
         * which is already reserved for zapper nvram ppv slot and need to update
         * other informations
         */
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_NVRAM_SLOT_NUM, purchaseInf->nvram_slot_number, prop_index);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_MakeAddEvent: ",
            "Values : time[0x%x] duration[0x%x] slot_no[%d]",
            event_program_loc->xtv_event_start_time.time,
            event_program_loc->xtv_event_duration,
            purchaseInf->nvram_slot_number));
    }

    update_content->num_of_properties = prop_index;
    return xstatus;
}

/* Make PDL content type */
XSTATUS LPSDP_MakePDLContentType(   _in_ UBYTE event_content_type,
                                    _in_out_ DBP_CONTENT_PROPERTY *update_prop,
                                    _in_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;

    LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPSDP_MakePDLContentType", "content type %ld",
        event_content_type));

    switch(event_content_type)
    {
        case CONTENT_TYPE_TRAILERS:
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_TRAILER,
                    TRUE, indx);
        }
            break;

        case CONTENT_TYPE_MARKETING_VIDEO:
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_MARKETING_VIDEO,
                    TRUE, indx);
        }
            break;

        case CONTENT_TYPE_HELP_VIDEO:
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_HELP_VIDEO,
                    TRUE, indx);
        }
            break;

        case CONTENT_TYPE_MOVIE:
            break;

        default:
            xstatus = XSTATUS_ERROR;
            break;
    }

    *prop_index = indx;

    return xstatus;
}

/******************************************************************************
 *  Function Name : IsValidReminderEvent
 *****************************************************************************/
 /*!
 *  \brief          Check whether the reminder event is valid.
 *
 *  \param          ULONG - xtv_prog_id.
 *
 *  \return         BOOLEAN.
 *                      TRUE if it is valid, FALSE otherwise.
 *
 *****************************************************************************/
static BOOLEAN IsValidReminderEvent(_in_ ULONG xtv_prog_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG start_time = 0;
    NDS_TIME current_time = {0};
    NDS_TIME event_time = {0};
    BOOLEAN is_valid = FALSE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "IsValidReminderEvent", "Entry"));

    xstatus = APIGetUtcNdsCurrentTime(&current_time);
    xstatus |= LPSDP_GetXTVEventStartTime(xtv_prog_id, &start_time);
    APIAnsiTimeTypeToNdsTime(&start_time, &event_time);

    /* Validate whether is event future */
    if ((xstatus == XSTATUS_OK) && (LPS_TIMEUTIL_Diff(current_time, event_time) <= 0))
    {
        is_valid = TRUE;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "IsValidReminderEvent",
                    " :prog_id[%d] is_valid[%d] current_time[%d:%d] event_time[%d:%d] start_time[%d] xstatus[0x%X]\n",
                    xtv_prog_id, is_valid, current_time.mjd, current_time.mutc,
                    event_time.mjd, event_time.mutc, start_time, xstatus));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "IsValidReminderEvent", "Exit"));

    return is_valid;
}

static XSTATUS MakeXTVEventFinalExpirationDate(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG indx = *prop_index;

    /* Set the Final Expiration date(FED).
       Currently FED is used for subscription based PDL assets.
       For other events it is zero.*/
    update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE;
    update_prop[indx].property_value.integer_value = booking_option->event_final_expiray_date;
    indx += 1;

    *prop_index = indx;

    return xstatus;
}


static XSTATUS MakeXTVEventAutoDeleteProperty(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG indx = *prop_index;

    /*Check for auto delete option on next boot -up*/
    if(booking_option->auto_delete == XTRUE)
    {
        update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_IS_DELETE_ON_BOOTUP;
        update_prop[indx].property_value.integer_value = booking_option->auto_delete;
        indx += 1;
    }

    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakePDLEventProgressivePlaybackOption(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                                    _out_ DBP_CONTENT_PROPERTY *update_prop,
                                                    _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG indx = *prop_index;

    /* Set Progressive Playback Option Property */
    if((XTV_BOOKING_TYPE_CONTENT_DOWNLOAD == (XTV_BOOKING_TYPE)booking_option->event_booking_type) ||
       (XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD == (XTV_BOOKING_TYPE)booking_option->event_booking_type))
    {
        update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_IS_PROGRESSIVE_VIEW_ALLOWED;
        update_prop[indx].property_value.integer_value = booking_option->progressive_playback;
        indx += 1;
    }

    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakeXTVEventCopyProperty(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                        _out_ DBP_CONTENT_PROPERTY *update_prop,
                                        _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG indx = *prop_index;

    /* Set the Copy property */
    update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_COPY_STATUS;
    update_prop[indx].property_value.integer_value = booking_option->copy_property;
    indx += 1;

    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakeXTVEventBookingPriority(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG indx = *prop_index;

    /* Set the Booking Priority */
    update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY;
    update_prop[indx].property_value.integer_value = booking_option->event_booking_priority;
    indx += 1;

    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakeXTVEventDiskStorageType(_in_ XTV_BOOKING_STATUS booking_status,
                                          _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index)
{
    XSTATUS	xstatus = XSTATUS_OK;
    ULONG indx = *prop_index;

    /* Retain the keep flag for Resumed Recordings */
    if(booking_status != XTV_BOOKING_STATUS_RESUME_RECORDING)
    {
      update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_KEEP_FLAG;
      update_prop[indx].property_value.integer_value = booking_option->event_disk_store_type;
      indx += 1;
    }

    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakeXTVEventDiskPartitionType(_in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                             _out_ DBP_CONTENT_PROPERTY *update_prop,
                                             _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG indx = *prop_index;

    /* Set the Disk Quota or Partition type */
    update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_DISK_QUOTA_ID;
    update_prop[indx].property_value.integer_value = booking_option->event_disk_partition_type;
    indx += 1;

    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakeXTVEventDVBServiceType(_in_ DVB_SERVICE_INFO *service_info,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;

    /* Set the DVB Service Type */
    update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_SERVICE_TYPE;
    update_prop[indx].property_value.integer_value = service_info->serv_type;
    indx += 1;

    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakeXTVEventServiceType(_in_ DVB_SERVICE_INFO *service_info,
                                       _out_ DBP_CONTENT_PROPERTY *update_prop,
                                       _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;

    /* Set the Radio Service Type */
    update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_RADIO_SERVICE_TYPE;
    update_prop[indx].property_value.integer_value = XFALSE;
    if(service_info->serv_type == SRVC_TYPE_DIGITAL_RADIO ||\
        service_info->serv_type == SRVC_TYPE_FM_RADIO )
    {
        update_prop[indx].property_value.integer_value = XTRUE;
    }

    indx += 1;
    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakeXTVEventResolutionType(_in_ DVB_SERVICE_INFO *service_info,
                                          _out_ DBP_CONTENT_PROPERTY *update_prop,
                                          _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;
    XSTREAM_DEFINITION_TYPE xstream_type;

    /* Set the stream type */
    LPSBOOK_GetXTVServiceResolutionTypeFromService(service_info, &xstream_type);

    update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE;
    update_prop[indx].property_value.integer_value = xstream_type;
    indx += 1;

    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakeXTVEventServiceChannelNumber(_in_ DVB_SERVICE_INFO *service_info,
                                                _out_ DBP_CONTENT_PROPERTY *update_prop,
                                                _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;

    /* Set the service number */
    update_prop[indx].pvr_property_id = EMD_PLANNER_PROP_CHANNEL_NUMBER;
    update_prop[indx].property_value.integer_value = service_info->pseudo_ch;
    indx += 1;

    *prop_index = indx;

    return xstatus;
}

static XSTATUS MakeXTVEventServiceName(_in_ EXTENDED_DVB_SERVICE_INFO *ext_service_info,
                                      _out_ DBP_CONTENT_PROPERTY *update_prop,
                                      _in_out_ ULONG *prop_index)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   indx = *prop_index;
    ULONG   length = 0;

    /* Set the service title */
    if((ext_service_info->title != NULL) && (ext_service_info->title_length > 0))
    {
        length = ext_service_info->title_length;
        if(length > MW_MAX_EVENT_NAME)
        {
            /*The program's channel name allowed max size = #MW_MAX_EVENT_NAME in CATALOG.*/
            length = MW_MAX_EVENT_NAME;
            APIStrnCpy((UBYTE *)f_xtv_str_buffer, (const UBYTE *)ext_service_info->title, (USHORT)length);
            memcpy(ext_service_info->title, f_xtv_str_buffer, (USHORT)length);
        }

        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CHANNEL_NAME,
            ext_service_info->title, length, indx);
    }

    *prop_index = indx;

    return xstatus;
}

XSTATUS LPSDP_CheckForReminderNotification(_in_ ULONG program_id,_in_ LOCATOR *loc)
    {
        XSTATUS                 xstatus                 = XSTATUS_ERROR ;
        XULONG                  start_time              = 0             ;
        NDS_TIME                current_time            = {0}           ;
        NDS_TIME                event_time              = {0}           ;
        LONG                    diff_in_sec             = 0             ;
        LONG                    reminder_notify_time    = 0             ;
        DBP_NOTIFY_PL    notification_payload = {0};

        xstatus = APIGetUtcNdsCurrentTime(&current_time);
        xstatus |= LPSDP_GetXTVEventStartTime(program_id, &start_time);
        APIAnsiTimeTypeToNdsTime(&start_time, &event_time);

    /*
     * Check if the event is NOT already started.
     * An PPV event can be booked after the event start time,
     * but the reminder notification should not be notified
     */
        if ((xstatus == XSTATUS_OK) && (LPS_TIMEUTIL_Diff(current_time, event_time) <= 0))
        {
            xstatus = XWRAP_SETUP_GetTimeBeforeReminder(&reminder_notify_time);
            if(xstatus == XSTATUS_OK)
            {
                reminder_notify_time = (reminder_notify_time + 1)/1000;
                xstatus = APIAddSecondsToNdsTime(&event_time, -reminder_notify_time);
            }

            if(xstatus == XSTATUS_OK)
            {
                diff_in_sec = LPS_TIMEUTIL_Diff(current_time, event_time);
                if(diff_in_sec > 0 )
                {
                /*
                 * This is a workaround bcoz PSC is not posting the NotifyRemind event for the
                 * event booked after Remind notify time & with in start time.
                 */
                    notification_payload.identifier = loc->loc.xtv_prog_id;
                    notification_payload.reason = E_XCATALOG_NOTIFY_PROGRAM_REMINDER;
                    LPSEVENT_NotifyXTVReminderToApp(&notification_payload);
                }
            }
        }

        return xstatus;
    }

XSTATUS LPSDP_GetEventRefFromProgID(_in_ ULONG prog_id, _out_ DVB_EVENT_REF *event_ref)
{
    SYSTEM_STATUS sstatus                   = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_RES_PROP_VALUE prop_val[2]	= {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT result               = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property[]    = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG prop_id_list[]                    =   {
                                                    EMD_PLANNER_PROP_PROGRAMID,
                                                    EMD_PLANNER_PROP_EVENT_REF
                                                };
    UBYTE offset                            = 0;

    if (event_ref != NULL)
    {
        /* Request properties */
        req_res.request = &request;
        request.content_req_prop.num_props = sizeof(prop_id_list)/sizeof(ULONG);
        request.content_req_prop.prop_id_list = &prop_id_list[0];
        request.filter_content.content_property = &ppvr_property[0];
        request.num_of_req_results = 1;

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            prog_id, request.filter_content.num_of_properties);

        /* Responce properties */
        req_res.result = &result;
        result.content_res_props = &prop_val[0];
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &prog_id, offset);
        DBP_UPDATE_PRIV_CONTENT_RES_PROP(prop_val, event_ref, sizeof(DVB_EVENT_REF), offset);

        sstatus = DBP_GetContentPropertiesEx(&req_res);
        if ((SYSTEM_STATUS_IS_OK(sstatus)) && (DBP_INVALID_PROGRAM_ID == prog_id))
        {
            sstatus = DP_API_STATUS_NOT_OK;
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "LPSDP_GetEventRefFromProgID",
                     "Data not exist:sstatus[%lu] prog_id[%lu]", sstatus, prog_id));
        }
    }

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

/* TODO : Remove LPSXCTLGSER_SetXTVEventBookingType function after all of its caller started using data provider */
XSTATUS LPSXCTLGSER_MakeXTVEventBookingType(_in_ ULONG prog_id, _in_ XTV_BOOKING_TYPE booking_type,
            _out_ DBP_CONTENT_PROPERTY *update_prop, ULONG *num_of_props)
{
    XSTATUS xstatus = XSTATUS_OK;
    XBOOL   is_remind = XFALSE;
    XBOOL   is_record = XFALSE;
    XBOOL   is_auto_tune = XFALSE;
    XULONG  xbooking_type = F_XBOOKING_TYPE_UNDEF;
    XSTATUS temp_xstatus = XSTATUS_ERROR;
    XULONG  ulong_value = XFALSE;

    ULONG   offset = 0;
    UBYTE   filter_stmt[BOOK_SQL_STR_LEN] = {0};
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id[1] = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_ELEMENT         filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;


    if((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND)
        ||(booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
    {
        is_remind = XTRUE;
    }
    else if(booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)
    {
        is_remind = XTRUE;
        is_auto_tune = XTRUE;
    }
    else if( (booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD) ||
             (booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD)  ||
             (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) ||
             (booking_type == XTV_BOOKING_TYPE_SERIES) )
    {
        is_record = XTRUE;
    }

    DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_RECORD, is_record, *num_of_props);
    DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_REMIND, is_remind, *num_of_props);
    if(is_remind == XTRUE)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_AUTO_TUNE, is_auto_tune, *num_of_props);
    }

    /* Initialize the filter properties */
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property,
        EMD_PLANNER_PROP_PROGRAMID,
        prog_id, filter_content_element.num_of_properties);
    filter_content_element.content_property = &ppvr_property[0];
    DBP_FormatContentQuery(&filter_content_element,
                                    &filter_stmt[0]);
    content_request.filter_str = &filter_stmt[0];

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_DURATION,
        content_request.content_req_prop.num_props);

    /* Initialize the result properties */
    content_request.num_of_req_results = 1;
    content_result.content_res_props = &ppvr_result_prop[0];
    DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
        &ulong_value, offset);

    /* Find the Program ID by providing Locator and Start time */
    temp_xstatus = (XSTATUS)DBP_GetContent(&content_request, &content_result);

    temp_xstatus = SYSTEM_STATUS_TO_XSTATUS(temp_xstatus);
/* CQ#275003 - convert the engine booking type to XTV booking type */
    if (booking_type == XTV_BOOKING_TYPE_SERIES)
    {
        xbooking_type = (F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES);
    }
#ifdef FEATURE_REMOTE_BOOKING
    else if((booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) ||
            (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND)||
            (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
    {
        /* F_XBOOKING_TYPE_REMBOOK is supported on XTV 1.4.9.5 stream onwards. */
        xbooking_type = F_XBOOKING_TYPE_REMBOOK;
    }
#endif /* FEATURE_REMOTE_BOOKING */
    else
    {
        xbooking_type = F_XBOOKING_TYPE_EXPLICIT;
    }
    /* Avoid the duplication of setting the same value in catalog property */
    if(temp_xstatus != XSTATUS_OK || ulong_value != xbooking_type)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_BOOKING_TYPE, xbooking_type, *num_of_props);
    }

    return xstatus;
}

XSTATUS LPSDP_SetXTVEventDiskInfo(_in_ ULONG program_id,
                                    _in_ XTV_EVENT_DISK_INFO *disk_info,
                                    _in_ XTV_DISK_RECORD_INFO disk_record_info_code)
{
    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    ULONG               prop_index = 0;
    DBP_CONTENT_ELEMENT filter_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT update_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY update_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    /* To update in PPVR - start */

    /* Fill Filter properties */

    filter_content_element.content_property = &filter_prop[0];
    DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
              program_id, filter_content_element.num_of_properties);

    if(disk_record_info_code == XTV_DISK_RECORD_INFO_SET_PARTION_TYPE)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_DISK_QUOTA_ID,
            disk_info->xtv_event_disk_partition_type, prop_index);
    }
    else if(disk_record_info_code == XTV_DISK_RECORD_INFO_SET_STORE_TYPE)
    {
        LPSEVENT_ResetUpdatedNotifiedToEPGFlag();
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_KEEP_FLAG,
            disk_info->xtv_event_disk_store_type, prop_index);
    }

    /* Link the properties */
    update_content_element.content_property = &update_prop[0];
    update_content_element.num_of_properties = prop_index;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_SetXTVEventDiskInfo: ",
        "code[%d] val[%d]", disk_record_info_code, update_prop[0].property_value.integer_value));
    /* Update the content with the list of properties */
    status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
    /* To update in PPVR - end */
    return SYSTEM_STATUS_TO_XSTATUS(status);
}

SYSTEM_STATUS LPSDP_FindAllRefEventsByIpProgramLoc(_in_ IP_EVENT_LOC *ip_locator,
        _in_out_ ULONG *num_items_found, _out_ ULONG *program_id_list)
{
    #define LPSDP_IP_PROG_LOC_MAX_PARAMS    (3)
    #define LPSDP_IP_PROG_LOC_FILTER_STR    (128)

    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[XCATALOG_MAX_SAME_REF_ITEMS] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    ULONG   cnt = 0;
    UBYTE   filter_stmt[LPSDP_IP_PROG_LOC_FILTER_STR]  = {0};
    ULONG   offset = 0;

    if(ip_locator != NULL && program_id_list != NULL && num_items_found != NULL)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_FindAllRefEventsByIpProgramLoc: ",
            "IP Locator [Catalogue ID:%d Group Program ID:%d IP Program ID:%d] num_items_found[%d]",
            ip_locator->catalogue_id, ip_locator->group_programme_id, ip_locator->programme_id,
            *num_items_found));
        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        pvr_prop_id = EMD_PLANNER_PROP_PROGRAMID;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Initialize the filter properties */

        PVRDB_AddInt(filter_stmt, EMD_PLANNER_PROP_IP_PROGRAM_ID,
            ip_locator->programme_id, SQL_AND);
        PVRDB_AddInt(filter_stmt, EMD_PLANNER_PROP_IS_SHOW,
            TRUE, SQL_AND);
        PVRDB_AddInt(filter_stmt, EMD_PLANNER_PROP_IS_DELETED,
            FALSE, NULL);
        offset = strnlen((char *)filter_stmt, LPSDP_IP_PROG_LOC_FILTER_STR);
        sprintf((char *)&filter_stmt[offset], " order by %s desc",
                (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID));

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_FindAllRefEventsByIpProgramLoc: ",
            "filter_stmt[%s]", filter_stmt));

        content_request.filter_str = &filter_stmt[0];
        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = *num_items_found;

        /* Initialize the result properties */
        for (cnt = 0; cnt < *num_items_found; cnt++)
        {
            ppvr_result_prop[cnt].integer_value = &program_id_list[cnt];
        }

        content_result.content_res_props = &ppvr_result_prop[0];

        /* Find the Program ID by providing Locator and Start time */
        status = DBP_GetContent(&content_request, &content_result);
        *num_items_found = content_result.num_of_results_filled;

#ifdef ENABLE_LPS_DBG
        for (cnt = 0; cnt < *num_items_found; cnt++)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_FindAllRefEventsByIpProgramLoc: ",
                "program_id[0x%x]", program_id_list[cnt]));
        }
#endif

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_FindAllRefEventsByIpProgramLoc: ",
            "status[0x%x] num_items_found[%d]", status, *num_items_found));
    }

    return status;
}


static XSTATUS LPSDP_MakeXTVEventPPVGracePeriod(
                            _in_        XUSHORT             event_booking_type,
                            _in_        PPV_TYPE            ppv_type,
                            _in_out_    DBP_CONTENT_ELEMENT *update_content
                           )
{
    ULONG   ippv_grace_period = 0;
    ULONG   oppv_grace_period = 0;
    STATUS  int_status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPSDP_MakeXTVEventPPVGracePeriod",
                    "Entry"));

    int_status = CLIENT_GetGracePeriodDuration(&ippv_grace_period,
                                               &oppv_grace_period
                                              );
    if(OK == int_status)
    {
        if(PPV_TYPE_IPPV == ppv_type)
        {
#ifdef FEATURE_IP_PDL
            if((XTV_BOOKING_TYPE_CONTENT_DOWNLOAD == event_booking_type) ||
               (XTV_BOOKING_TYPE_CONTENT_DOWNLOAD == event_booking_type)
              )
            {
                ippv_grace_period = 0;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "LPSDP_MakeXTVEventPPVGracePeriod",
                         "Overriden ippv_grace_period to Zero for PDL IPPV event"));
            }
#endif
            DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                        EMD_PLANNER_PROP_GP_CORRECTION,
                                        ippv_grace_period,
                                        update_content->num_of_properties
                                       );
            xstatus = XSTATUS_OK;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPSDP_MakeXTVEventPPVGracePeriod",
                     "IPPV Grace Period[%u]", ippv_grace_period));
        }
        else if(PPV_TYPE_OPPV == ppv_type)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                        EMD_PLANNER_PROP_GP_CORRECTION,
                                        oppv_grace_period,
                                        update_content->num_of_properties
                                       );
            xstatus = XSTATUS_OK;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPSDP_MakeXTVEventPPVGracePeriod",
                     "OPPV Grace Period[%u]", oppv_grace_period));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "LPSDP_MakeXTVEventPPVGracePeriod",
                     "Unhandled/Unsupported ppv_type[%u]", ppv_type));
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "LPSDP_MakeXTVEventPPVGracePeriod",
                   "status = %u", xstatus));
    return xstatus;
}


static XSTATUS MakeXTVEventCaServiceData(
                        _in_        ULONG               acount_slot_id,
                        _in_        ULONG               ca_service_id,
                        _in_out_    UBYTE               *ca_service_data,
                        _in_out_    DBP_CONTENT_ELEMENT *update_content
                       )
{
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MakeXTVEventCaServiceData",
                    "Entry"));

    ca_service_data[0] = IPPV_RECORD_HANDLE_DESCRIPTOR_TAG;
    ca_service_data[1] = IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH;

#ifndef CPU_BIG_ENDIAN
    /* ca service descriptor : ca slot number */
    ca_service_data[2] = (XUCHAR) ((acount_slot_id & 0x0000FF00UL) >> 8);
    ca_service_data[3] = (XUCHAR) (acount_slot_id & 0x000000FFUL);
    /* ca service descriptor : ca service id */
    ca_service_data[4] = (XUCHAR) ((ca_service_id & 0xFF000000UL) >> 24);
    ca_service_data[5] = (XUCHAR) ((ca_service_id & 0x00FF0000UL) >> 16);
    ca_service_data[6] = (XUCHAR) ((ca_service_id  & 0x0000FF00UL) >> 8);
    ca_service_data[7] = (XUCHAR) (ca_service_id  & 0x000000FFUL );
#else
    *((XUSHORT *)(ca_service_data + 2)) = (XUSHORT) acount_slot_id;
    *((XULONG *)(ca_service_data + 4)) = ca_service_id;
#endif

    DBP_UPDATE_PRIV_CONTENT_PROP(update_content->content_property,
                                 EMD_PLANNER_PROP_CA_SERV_DATA,
                                 ca_service_data,
                                 CA_SERV_DATA_LENGTH,
                                 update_content->num_of_properties
                                );

    DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                EMD_PLANNER_PROP_CA_SERV_DATA_LENGTH,
                                CA_SERV_DATA_LENGTH,
                                update_content->num_of_properties
                               );

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "MakeXTVEventCaServiceData",
                   "status = %u", XSTATUS_OK));
    return XSTATUS_OK;
}


static XSTATUS MakeXTVEventOPPVData(
                        _in_        LPS_BOOKING_PURCHASE_INFO   *ppv_data,
                        _in_out_    DBP_CONTENT_ELEMENT         *update_content,
                        _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc)
{
    XULONG  start_time = 0;
    ULONG   expiration_duration = 0;    /* in seconds */
    XBOOL   is_ca_viewed = XFALSE;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MakeXTVEventOPPVData",
                    "Entry"));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "MakeXTVEventOPPVData",
             "expiration date[%u]", (ppv_data->purchase_id_data).expiration_date));

    if(0 == (ppv_data->purchase_id_data).expiration_date)
    {
        expiration_duration = (CLIENT_GetDefaultPPVExpirationDuration() * 3600);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "MakeXTVEventOPPVData",
                 "client default expiration date[%u]", expiration_duration));

        if(0 == expiration_duration)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                        EMD_PLANNER_PROP_MED,
                                        0U,
                                        update_content->num_of_properties
                                       );
            xstatus = XSTATUS_OK;
        }
        else
        {
            /** TODO: needs to get eventStartTime in different way when this funtcion
             * getting called from 'LPS_API_BookEvent'.
             */
            if (DBP_INVALID_PROGRAM_ID != ppv_data->xtv_event_locator.loc.xtv_prog_id)
            {
                //LPSDP_GetXTVEventStartTime(ppv_data->xtv_event_locator.loc.xtv_prog_id, &start_time);
            }

            if (prog_event_loc != NULL)
            {
                start_time=prog_event_loc->xtv_event_start_time.time;
            }

            DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                        EMD_PLANNER_PROP_MED,
                                        start_time + expiration_duration,
                                        update_content->num_of_properties
                                       );
            xstatus = XSTATUS_OK;
        }
    }
    else
    {
        is_ca_viewed = (((ppv_data->purchase_id_data).viewed == XTRUE) ? XTRUE : XFALSE);
        DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                    EMD_PLANNER_PROP_IS_CA_VIEWED,
                                    is_ca_viewed,
                                    update_content->num_of_properties
                                   );

        DBP_UPDATE_CHAR_CONTENT_PROP(update_content->content_property,
                                     EMD_PLANNER_PROP_PRICE,
                                     ppv_data->price_array,
                                     EPGE_MAX_PRICE_STRING_LENGTH,
                                     update_content->num_of_properties
                                    );

        DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                    EMD_PLANNER_PROP_MED,
                                    (ppv_data->purchase_id_data).expiration_date,
                                    update_content->num_of_properties
                                   );
        xstatus = XSTATUS_OK;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "MakeXTVEventOPPVData",
                 "is_ca_viewed[%u], price[%s], expiration date[%u]",
                 is_ca_viewed, ppv_data->price_array, (ppv_data->purchase_id_data).expiration_date));
    }

    if((XSTATUS_OK == xstatus) &&
       ('\0' == ppv_data->price_array[0])
      )
    {
        /* TODO: Bharti has a requirement of displaying the price infirmation for an OPPV event which
         * is received from APIGetOPPVEventPriceInfo(). So, Engine will internally set the
         * E_XCATALOG_PROP_PRICE_STR property if application doesn't give the price string.
         * The same can be queried by application when display through
         * XTVEvent.getPurchaseInfo().getPriceString().
         */
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "MakeXTVEventOPPVData",
                   "status = %u", xstatus));
    return xstatus;
}


static XSTATUS MakeXTVEventIPPVData(
                        _in_        LPS_BOOKING_PURCHASE_INFO   *ppv_data,
                        _in_        XUSHORT                     event_booking_type,
                        _in_out_    UBYTE                       *ca_service_data,
                        _in_out_    DBP_CONTENT_ELEMENT         *update_content
                       )
{
    XBOOL   is_ca_viewed = XFALSE;

#ifdef ENABLE_SEK_KR_CONVERSION
    char *substring = NULL;
    char src_str[]="SEK";
    /* slen = length of "SEK" */
    int slen=3;
#endif
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MakeXTVEventIPPVData",
                    "Entry"));

#ifdef ENABLE_SEK_KR_CONVERSION
    /* This is not a generic implementation,This is specific for viasat project */
    /* The requirement is to replace string 'SEK' in price array with 'kr' before storing */
    /* in the databases. The string will be queried from companion device */
    if((EOK == strstr_s((char*)ppv_data->price_array, EPGE_MAX_PRICE_STRING_LENGTH, src_str, slen, &substring)) &&
            substring != NULL) {
        sprintf(substring,"%s","kr");
    }
#endif

    is_ca_viewed = (((ppv_data->purchase_id_data).viewed == XTRUE) ? XTRUE : XFALSE);
    DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                EMD_PLANNER_PROP_IS_CA_VIEWED,
                                is_ca_viewed,
                                update_content->num_of_properties
                               );

    DBP_UPDATE_CHAR_CONTENT_PROP(update_content->content_property,
                                 EMD_PLANNER_PROP_PRICE,
                                 ppv_data->price_array,
                                 EPGE_MAX_PRICE_STRING_LENGTH,
                                 update_content->num_of_properties
                                );

    if((TAG)INVALID_CARD_SLOT_NUMBER != ppv_data->purchase_slot_number)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                    EMD_PLANNER_PROP_PURCHASE_TAG,
                                    ppv_data->purchase_slot_number,
                                    update_content->num_of_properties
                                   );

        MakeXTVEventCaServiceData((ULONG)(ppv_data->purchase_slot_number),
                                  (ppv_data->purchase_id_extra_data).ca_service_id,
                                  ca_service_data,
                                  update_content
                                 );
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "MakeXTVEventIPPVData",
             "is_ca_viewed[%u], price[%s], purchase slot number[%u]",
             is_ca_viewed, ppv_data->price_array, ppv_data->purchase_slot_number));

    LPSDP_MakeXTVEventPPVGracePeriod(event_booking_type,
                                     PPV_TYPE_IPPV,
                                     update_content
                                    );

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "MakeXTVEventIPPVData",
                   "status = %u", XSTATUS_OK));
    return XSTATUS_OK;
}


XSTATUS LPSDP_MakeXTVEventPPVData(
                        _in_        LPS_BOOKING_PURCHASE_INFO   *ppv_data,
                        _in_        XUSHORT                     event_booking_type,
                        _in_out_    UBYTE                       *ca_service_data,
                        _in_out_    DBP_CONTENT_ELEMENT         *update_content,
                        _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPSDP_MakeXTVEventPPVData",
                    "Entry"));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "LPSDP_MakeXTVEventPPVData",
             "ppv_type[%u]", ppv_data->ppv_type));

    if((PPV_TYPE_OPPV == ppv_data->ppv_type) ||
       (PPV_TYPE_MOPPV == ppv_data->ppv_type)
      )
    {
        xstatus = MakeXTVEventOPPVData(ppv_data,
                                       update_content,
                                       prog_event_loc);
    }
    else if((PPV_TYPE_IPPV == ppv_data->ppv_type) ||
            (PPV_TYPE_MIPPV == ppv_data->ppv_type)
           )
    {
        xstatus = MakeXTVEventIPPVData(ppv_data,
                                       event_booking_type,
                                       ca_service_data,
                                       update_content
                                      );
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "LPSDP_MakeXTVEventPPVData",
                 "Unhandled/Unsupported ppv_type[%u]", ppv_data->ppv_type));
    }

    if(XSTATUS_OK == xstatus)
    {
        xstatus = MakeXTVEventPPVType(ppv_data->ppv_type,
                                      update_content
                                     );
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "LPSDP_MakeXTVEventPPVData",
                   "status = %u", xstatus));
    return xstatus;
}


XSTATUS MakeXTVEventPPVType(_in_        PPV_TYPE            ppv_type,
                            _in_out_    DBP_CONTENT_ELEMENT *update_content
                           )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MakeXTVEventPPVType",
                    "Entry"));

    switch(ppv_type)
    {
        case PPV_TYPE_IPPV:
        case PPV_TYPE_MIPPV:
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                        EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV,
                                        XTRUE,
                                        update_content->num_of_properties
                                       );
            xstatus = XSTATUS_OK;
            break;
        }

        case PPV_TYPE_OPPV:
        case PPV_TYPE_MOPPV:
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                        EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV,
                                        XTRUE,
                                        update_content->num_of_properties
                                       );
            xstatus = XSTATUS_OK;
            break;
        }

        default:
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "MakeXTVEventPPVType",
                     "Unhandled/Unsupported ppv_type[%u]", ppv_type));
            break;
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "MakeXTVEventPPVType",
                   "status = %u", xstatus));
    return xstatus;
}

/* check - to remove the above function when its all callers are modified to pass program id */
/*Update XTV Event Properties */
XSTATUS LPS_API_DPSetXTVEventEPGProps(_in_ ULONG prog_id)
{
    XSTATUS         xstatus = XSTATUS_ERROR;
    STATUS          status =  ERROR;
    LOCATOR         event_locator = {0};
    LOCATOR         service_locator = {0};
    EXTENDED_EVENT_INFO         evt_ext_info = {0};
    EXTENDED_DVB_SERVICE_INFO   ext_service_info = {0};
    EPG_SERVICE_INFO            serv_info = {{0}};
    DVB_SERVICE_INFO dvb_service_info = {{0}};
    XSTREAM_DEFINITION_TYPE     xservice_type = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
    XULONG  xbooking_type = F_XBOOKING_TYPE_UNDEF;
    UBYTE   srv_title[MAX_DVB_TITLE + 1] = {0};
    UBYTE   epg_info_data[EPGE_MAX_EPG_BIT_INFO_LENGTH+1] = {0};
    LOCATOR xtv_event_loc = {0};
    XBOOL   is_service_info_available = XTRUE;
    UBYTE   event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};
    UBYTE   event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    UBYTE *content_ID = NULL;
    USHORT content_ID_len = 0;
#ifdef ENABLE_FORM_TBR_TITLE_IN_MW
    XULONG start_time = 0;
    XSIGNUP_ID signup_id= 0;
    XULONG manual_record_frequency = 0;
    UBYTE tbr_title[MW_MAX_EVENT_NAME]={0};
#endif
    SYSTEM_STATUS   sys_status = DP_API_STATUS_NOT_OK;
    ULONG           offset = 0;
    ULONG           prop_index = 0;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
#ifdef ENABLE_FORM_TBR_TITLE_IN_MW
    EMD_PLANNER_PROP    pvr_prop_id[4] = INITIALIZE_EMD_PLANNER_PROP;
#else
    EMD_PLANNER_PROP    pvr_prop_id[2] = INITIALIZE_EMD_PLANNER_PROP;
#endif
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[4] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_ELEMENT         update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY        update_prop[13] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

    /* Initialize the result properties */
    content_result.content_res_props = &ppvr_result_prop[0];

    /* Initialize the filter properties */
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property,EMD_PLANNER_PROP_PROGRAMID,
        prog_id, content_request.filter_content.num_of_properties);
    content_request.filter_content.content_property = &ppvr_property[0];

    /* Sort as NONE and Index to begin with as Zero. */
    content_request.num_of_req_results = 1;

    /* During signup adds new events in planner db, only program id added first and application gets
     * ADDED notification and starts processing as it is higher priority task than SIGNUP task.
     *
     * So blocking the the application by requesting the catalog lock to make sure that SIGNUP
     * updates mandatory props of add booking.
     *
     * Cleaner solution is: Pass all the properties in DBP_AddProgram() - before calling XCATALOG_AddManualItemEx() in xpush\Manrec.c
     */
    if(XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(LPSXCTLGSER_GetXTVGeneralCatalogHandle()))
    {
        LPSXCTLGSER_UnLockXTVCatalog(LPSXCTLGSER_GetXTVGeneralCatalogHandle());
        xstatus = LPSDP_GetEventRefFromProgID(prog_id, &event_locator.loc.evt_ref);
    }

    if (xstatus == XSTATUS_OK)
    {
        event_locator.loc_type = LOCATOR_TYPE_DVB_EVENT;
        service_locator.loc_type  = LOCATOR_TYPE_DVB_SERVICE;
        service_locator.loc.srv_ref.service_id = event_locator.loc.evt_ref.service_id;
        service_locator.loc.srv_ref.original_network_id = event_locator.loc.evt_ref.original_network_id;
        service_locator.loc.srv_ref.transport_stream_id = event_locator.loc.evt_ref.transport_stream_id;
        /* Update event cache type and index from service information */
        if (OK == (status = LPSSERVICE_GetEPGServiceInfoFromServiceLocator(
                    &service_locator, &serv_info)))
        {
            service_locator.extra_info.cache_info = serv_info.serv_locator.extra_info.cache_info;
            event_locator.extra_info.cache_info = serv_info.serv_locator.extra_info.cache_info;
        }

        xstatus |= STATUS_TO_XSTATUS(status);
        if(XSTATUS_OK != xstatus)
        {
            is_service_info_available = XFALSE;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp ",
            "is_service_info_available = %d", is_service_info_available));
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_BOOKING_TYPE, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
            &xbooking_type, offset);

        if (EPGE_MAX_EPG_BIT_INFO_LENGTH > 0)
        {
            DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                EMD_PLANNER_PROP_EPG_INFO_BITS, content_request.content_req_prop.num_props);
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(content_result.content_res_props,
                epg_info_data, EPGE_MAX_EPG_BIT_INFO_LENGTH, offset);
        }
#ifdef ENABLE_FORM_TBR_TITLE_IN_MW
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                     EMD_PLANNER_PROP_EVENT_START_TIME, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                     &start_time, offset);

        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
                     EMD_PLANNER_PROP_SIGNUP_HDL_ID, content_request.content_req_prop.num_props);
        DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props,
                     &signup_id, offset);
#endif
        /* Find the Program ID by providing Locator and Start time */
        sys_status = DBP_GetContent(&content_request, &content_result);
        xstatus |= SYSTEM_STATUS_TO_XSTATUS(sys_status);

        /*if any of SDBM_API_GetEPGServiceInfoFromServiceLocator or GetXTVEventNumberProperty fails we should not
         * set any other property here.*/
        if (xstatus == XSTATUS_OK)
        {
            /*Only for TBR need to set the event service name and event service num. not for XPUSH or SERIES LINK */
            if  (((xbooking_type &  F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING) &&
                (((xbooking_type & F_XBOOKING_TYPE_PUSH ) != F_XBOOKING_TYPE_PUSH)  &&
                ((xbooking_type & F_XBOOKING_TYPE_SERIES) !=  F_XBOOKING_TYPE_SERIES)))
            {

                /*set service channel number.*/
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp ",
                    ": Event Service channel Number for TBR."));

               /*ULive00677442 need not check the return status of this API as we will always update the
                               eventpropsUpdatedValue.*/
                DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                    EMD_PLANNER_PROP_CHANNEL_NUMBER, serv_info.pseudo_ch, prop_index);

                ext_service_info.title = srv_title;
                ext_service_info.title_length = MAX_DVB_TITLE;
                /*set service channel name*/
                xstatus = LPSSERVICE_GetDVBServiceExtendedInfo(
                            &service_locator, &ext_service_info);
                if (xstatus == XSTATUS_OK)
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp",
                        ": Event Service Name for TBR."));

                    /*ULive00677442 need not check the return status of this API as we will always update the
                                    eventpropsUpdatedValue.*/
                    DBP_UPDATE_CHAR_CONTENT_PROP(update_prop,
                        EMD_PLANNER_PROP_CHANNEL_NAME, ext_service_info.title,
                        ext_service_info.title_length, prop_index);
                }
#ifdef ENABLE_FORM_TBR_TITLE_IN_MW
                /* Since required Db properties are not available during signup add and signup resolve in Manrec,
                so forming TBR title unique for each event when TBR recurrence is booked as per Skymexico IVP project requirement */
                xstatus = LPS_API_XSignupGetManualRecordFrequency(signup_id, &manual_record_frequency);
                if(xstatus == XSTATUS_OK)
                {
                    xstatus = LPSDP_FormTBRTitle((USHORT)serv_info.pseudo_ch,start_time,manual_record_frequency,tbr_title);
                    if(xstatus == XSTATUS_OK)
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp",
                                        ": LPSDP_FormTBRTitle() successful."));
                        /* Set TBR title */
                        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop,EMD_PLANNER_PROP_TITLE, tbr_title,
                            MW_MAX_EVENT_NAME, prop_index);
                    }
                    else
                    {
                        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp: ",
                                      ": LPSDP_FormTBRTitle()  failed"));
                    }
                }
                else
                {
                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp: ",
                                ":Failed to get manual record frequency so TBR title preparation for recurrence failed"));
                }
#endif
            }
            else /*if not a TBR*/
            {
                evt_ext_info.event_title = event_title;
                evt_ext_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
                evt_ext_info.event_synopsis = event_synposis;
                evt_ext_info.event_synopsis_length = SYNOPSIS_MAX_SIZE;
                xstatus = LPSDVBEIM_GetExtendedEventInfo(&event_locator,  &evt_ext_info);

                if(xstatus == XSTATUS_OK)
                {
                    /* Setting content bit */
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp",
                        ": set content info."));
                    DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                        EMD_PLANNER_PROP_CONTENT_FLAG, evt_ext_info.event_content, prop_index);

                    /* Set event rating */
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp",
                        ": set Event Rating."));
                    /* ULive00677442 need not check the return status of this API as we will always update the
                                   eventpropsUpdatedValue */
                    DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                        EMD_PLANNER_PROP_PARENTAL_RATING, evt_ext_info.event_rating, prop_index);
                    DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                        EMD_PLANNER_PROP_GENRE, (evt_ext_info.event_genre & 0xF0) >> 4, prop_index);
                    DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                        EMD_PLANNER_PROP_SUBGENRE, evt_ext_info.event_genre & 0x0F, prop_index);
                }
            }

            /* Setting the EPG private data to XTV */
            if (EPGE_MAX_EPG_BIT_INFO_LENGTH > 0)
            {
                /* if and only if getting of epg info bit and xtv locator is success
                we need to set the epg info bit property with XTV */
                xtv_event_loc.loc.xtv_prog_id = prog_id;
                LPSXCTLGSER_SetXTVEventPrivateData(&xtv_event_loc,
                                        XTV_EPG_INFO_BIT,epg_info_data);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp",
                    ": Event private data set."));
            }

            /*Set resolution type.*/
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp",
                ": Event Resolution Type."));
            /* LPSBOOK_GetXTVServiceResolutionTypeFromService needs only service reference and service type as part service info */
            dvb_service_info.serv_type = serv_info.serv_type;
            dvb_service_info.serv_ref = service_locator.loc.srv_ref;
            LPSBOOK_GetXTVServiceResolutionTypeFromService(&dvb_service_info, &xservice_type);

            /*ULive00677442 need not check the return status of this API as we will always update the
                          eventpropsUpdatedValue.*/
            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE, (XULONG)xservice_type, prop_index);
            /* Set service type, if radio service. */
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp",
                ": Event Service Type."));
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_RADIO_SERVICE_TYPE,
                ((serv_info.serv_type == SRVC_TYPE_DIGITAL_RADIO) || (serv_info.serv_type == SRVC_TYPE_FM_RADIO) ? XTRUE : XFALSE),
                prop_index);
            /* To set the DVB service type value */
            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                EMD_PLANNER_PROP_SERVICE_TYPE, (ULONG)serv_info.serv_type, prop_index);
        }

        /* ULive00957013: Don't call LPSXCTLGSER_SetXTVEventPropsUpdatedValue()
         * if service information is not avaiable for a TBR */
        if ((!is_service_info_available) &&
                (((xbooking_type &  F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING) &&
                (((xbooking_type & F_XBOOKING_TYPE_PUSH ) != F_XBOOKING_TYPE_PUSH)  &&
                ((xbooking_type & F_XBOOKING_TYPE_SERIES) !=  F_XBOOKING_TYPE_SERIES))))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp",
                ": Service info unavailable; Not setting the properties for a TBR event!"));
        }
        else
        {
             /*ULive00677442 need not check the status before updating the eventpropsUpdatedValue,
                   we will always update it first time only*/
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp",
                ": Event properties updated successfully. Setting the catalog property."));

            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED, (ULONG)TRUE, prop_index);
        }

        if(((xbooking_type & F_XBOOKING_TYPE_SERIES) ==  F_XBOOKING_TYPE_SERIES) ||
            ((xbooking_type & F_XBOOKING_TYPE_PUSH) ==  F_XBOOKING_TYPE_PUSH))
        {
            content_ID = (UBYTE *)APIMalloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            if(NULL != content_ID)
            {
               content_ID_len = sprintf((char *)content_ID, "dvb://%hu.%hu.%hu;%hu", (event_locator.loc.evt_ref.original_network_id),
                                                     (event_locator.loc.evt_ref.transport_stream_id),
                                                     (event_locator.loc.evt_ref.service_id),
                                                     (event_locator.loc.evt_ref.event_id));
                content_ID_len +=1;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCTLGSER_SetXTVEventEPGPropsDp: ",
                                                    "Content/Instance ID[%s]",content_ID));

                DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CONTENTID,
                                                        content_ID, content_ID_len, prop_index);
                DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_INSTANCE_ID,
                                                        content_ID, content_ID_len, prop_index);

                /*TO DO : content id and instance id population of series events for IP services has to be handled*/
            }

        }

        /* Link the properties */
        update_content_element.content_property = &update_prop[0];
        update_content_element.num_of_properties = prop_index;

#ifdef ENABLE_IBSI_SUPPORT
        xstatus |= LPS_API_AddIBSIContentID(&event_locator, &update_content_element);
#endif
        /* Update the content with the list of properties */
        sys_status = DBP_UpdateContent(&content_request.filter_content,
                                         &update_content_element, 1);
        if(content_ID != NULL)
        {
            APIFree(content_ID);
        }
        xstatus = STATUS_TO_XSTATUS(sys_status);
    }

    return  xstatus;
}

#ifdef ENABLE_FORM_TBR_TITLE_IN_MW
/* Form title when TBR once or recurrence is booked */
 XSTATUS LPSDP_FormTBRTitle
(
                            _in_        USHORT channel_number,
                            _in_        XULONG start_date_time,
                            _in_        XULONG manual_record_frequency,
                            _out_       UBYTE *tbr_title)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEMTIME_CLOCK_CALENDAR clockcalendar = {0};
    SYSTEM_STATUS  sysutil_status = SYSTEMTIME_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE time_to_convert = 0;
    char *frequency_as_str = NULL;

    time_to_convert = (SYSTEMTIME_TIMEDATE)start_date_time;
    sysutil_status = SYSTEMTIME_UtcToLocal(&time_to_convert);
    if (SYSTEMTIME_STATUS_OK == sysutil_status)
    {
        sysutil_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(
            time_to_convert, &clockcalendar);

        /* Just to avoid exceeding array boundary , month values starts with Jan-1,Feb-2,
          * weekdays values starts with mon-0, tue-1
        */
        if (SYSTEMTIME_STATUS_OK == sysutil_status)
        {
            if ((clockcalendar.month > NUM_OF_MONTHS_IN_CALENDAR)
                     || (clockcalendar.month == 0)
                     || (clockcalendar.day_of_week >= NUM_OF_DAYS_PER_WEEK))
            {
                sysutil_status = SYSTEMTIME_STATUS_OUT_OF_RANGE;
            }
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_FormTBRTitle",
                ": SYSTEMTIME_ConvertTimeDateToClockCalendar() failed"));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSDP_FormTBRTitle: ",
                  "SYSTEMTIME_UtcToLocal() failed"));
    }

    if(sysutil_status == SYSTEMTIME_STATUS_OK)
    {
        switch(manual_record_frequency)
        {
            case MANUAL_RECORD_FREQUENCY_WEEKLY:
                frequency_as_str = TBR_NAME_SUBSTRING_WEEKLY;
                break;
            case MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY:
                frequency_as_str = TBR_NAME_SUBSTRING_WEEKDAYS;
                break;
            case MANUAL_RECORD_FREQUENCY_DAILY:
                frequency_as_str = TBR_NAME_SUBSTRING_DAILY;
                break;
             default:
                LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_FormTBRTitle: ",
                        "Undefined frequency type"));
                break;
        }
        if (manual_record_frequency == MANUAL_RECORD_FREQUENCY_ONCE)
        {
            /* Format : "PChNo_ddmmyyyy_hh:mm_freq" =>"Example : "103_19Jul2018_21:45" */
            APISprintf(CHARSET_ANSI, tbr_title, (UBYTE *)"%d_%d%s%d_%2d:%2d", channel_number,clockcalendar.day, tbr_month[(clockcalendar.month - 1)],clockcalendar.year,
                    clockcalendar.hour,clockcalendar.minute);
            xstatus = XSTATUS_OK;
        }
        else
        {
            /* Format : "PChNo_ddmmyyyy_hh:mm_freq" =>"Example : "103_19Jul2018_21:45_Daily" */
            APISprintf(CHARSET_ANSI, tbr_title, (UBYTE *)"%d_%d%s%d_%2d:%2d_%s", channel_number,clockcalendar.day, tbr_month[(clockcalendar.month - 1)],clockcalendar.year,
                        clockcalendar.hour,clockcalendar.minute,frequency_as_str);
            xstatus = XSTATUS_OK;
        }
    }

    return  xstatus;
}
#endif

/* Get the property after updating EPG event property if required. Only cached item */
XSTATUS LPSDP_GetPropertyUpdatingEPGEventProp(_in_ LOCATOR* xtv_event_loc,
                                              _in_ ULONG property,
                                              _out_ ULONG *value)
{
#define GET_PROP_UPDATING_EPG_PROP_NUM    (2)
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_list[GET_PROP_UPDATING_EPG_PROP_NUM] = {0,0};
    ULONG properties[GET_PROP_UPDATING_EPG_PROP_NUM] = {0};

    if ((NULL == xtv_event_loc) || (NULL == value))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSDP_GetPropertyUpdatingEPGEventProp: ",
            "Returning with NULL Param"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPSDP_GetPropertyUpdatingEPGEventProp", "Entry"));
    LPS_MUTEX_LOCK;

    /* Always ask for is epg props updated as well, so we can find whether to go to get and
        set or not */
    pvr_prop_list[0] = EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED;
    pvr_prop_list[1] = property;

    xstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                                        (ULONG *)&pvr_prop_list,
                                        (ULONG *)&properties,
                                        GET_PROP_UPDATING_EPG_PROP_NUM);

    /* Updated event info and query again */
    if ((XSTATUS_OK == xstatus) && (FALSE == properties[0]))
    {
        LPS_API_DPSetXTVEventEPGProps(xtv_event_loc->loc.xtv_prog_id);

        xstatus = LPS_API_DPGetCacheProperty(xtv_event_loc->loc.xtv_prog_id,
                                            (ULONG *)&pvr_prop_list,
                                            (ULONG *)&properties,
                                            GET_PROP_UPDATING_EPG_PROP_NUM);

    }

    if (XSTATUS_OK == xstatus)
    {
        *value = (ULONG)properties[1];
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSDP_GetPropertyUpdatingEPGEventProp",
            "property[%u] *value[%d]", property, *value));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPSDP_GetPropertyUpdatingEPGEventProp", "Exit"));
    return xstatus;
}

XSTATUS LPSDP_FindAllRefEventsByIpProgramLocExt(_in_ IP_EVENT_LOC *ip_locator,
        _in_out_ ULONG *num_items_found, _out_ ULONG *program_id_list)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;

    sys_status = LPSDP_FindAllRefEventsByIpProgramLoc(ip_locator, num_items_found, program_id_list);
    if (sys_status == DP_API_STATUS_OK)
    {
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}
XSTATUS LPSDP_IsPdlGroupLocked(_in_ LOCATOR *group_locator, XBOOL *value)
{
    UBYTE pdl_group_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;;
    DBP_CONTENT_PROPERTY ppvr_property[3]= {INITIALIZE_DBP_CONTENT_PROPERTY,INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG group_hash_key = 0;
    ULONG num_locked_elems = 0;
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPSDP_IsPdlGroupLocked", "Entry"));

    xstatus = LPS_API_UTIL_GetGroupFromCU(group_locator->content_identifier, pdl_group_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    if (xstatus == XSTATUS_OK)
    {
        group_hash_key = DB_UTIL_GetHash((char*)pdl_group_id);

        /* Search for PDL assets with KEEP Flag set (Locked) belonging to the PDL Group */
        ppvr_property[0].pvr_property_id = EMD_PLANNER_PROP_KEEP_FLAG;
        ppvr_property[0].property_value.integer_value = TRUE;

        ppvr_property[1].pvr_property_id = EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY;
        ppvr_property[1].property_value.integer_value = group_hash_key;

        ppvr_property[2].pvr_property_id = EMD_PLANNER_PROP_IS_DELETED;
        ppvr_property[2].property_value.integer_value = FALSE;

        content_element.num_of_properties = 3;
        content_element.content_property = ppvr_property;

        sstatus = DBP_GetContentCount(&content_element, &num_locked_elems);
        if (sstatus == DP_API_STATUS_OK)
        {
            LPS_MSG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "LPSDP_IsPdlGroupLocked", "Num Elements locked: %d for PDL Group ID: %s ", num_locked_elems, pdl_group_id));
            if (num_locked_elems > 0)
            {
                *value = XTRUE;
            }
            else
            {
                *value = XFALSE;
            }

            xstatus = XSTATUS_OK;
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsPdlGroupLocked :",
                "DBP_GetContentCount failed with sstatus: 0X%x", sstatus));
            xstatus = XSTATUS_ERROR;
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsPdlGroupLocked :",
            "LPS_API_UTIL_GetGroupFromCU failed with xstatus: 0X%x", xstatus));
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
                   "LPSDP_IsPdlGroupLocked", "Exit"));
    return xstatus;
}


/*  PDL Download Status Info */
XSTATUS LPSDP_GetPDLEventInfo(_in_   LOCATOR* event_locator, _out_ PDL_EVENT_INFO*  pdl_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL   is_trailer = XFALSE;
    XBOOL   is_help_video = XFALSE;
    XBOOL   is_marketing_video = XFALSE;
    XBOOL   progressive_playback_allowed = XFALSE;
    XULONG  catchup_start_time = 0;
    SYSTEM_STATUS dbp_status = DP_API_STATUS_NOT_OK;
#define NUM_PROPS_PDL_EVENT_INFO    6
    DBP_CONTENT_PROPERTY ppvr_res_content[NUM_PROPS_PDL_EVENT_INFO] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPSDP_GetPDLEventInfo", "Entry"));

    result.num_of_properties = NUM_PROPS_PDL_EVENT_INFO;
    result.content_property = ppvr_res_content;

    ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_CONTENT_SRC_URL;
    ppvr_res_content[0].property_value.char_value.char_value = pdl_info->url;
    ppvr_res_content[0].property_value.char_value.length = (MAX_CONTENT_URL_LEN + 1);

    ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_IS_PROGRESSIVE_VIEW_ALLOWED;
    ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_IS_TRAILER;
    ppvr_res_content[3].pvr_property_id = EMD_PLANNER_PROP_IS_MARKETING_VIDEO;
    ppvr_res_content[4].pvr_property_id = EMD_PLANNER_PROP_IS_HELP_VIDEO;
    ppvr_res_content[5].pvr_property_id = EMD_PLANNER_PROP_CATCHUP_EVT_START_TIME;

    dbp_status = DBP_GetContentProperties(event_locator->loc.xtv_prog_id,
                                          &result);

    if(DP_API_STATUS_OK == dbp_status)
    {
        /* URL would have memcpy'd during above DBP_GetContentProperties call */
        progressive_playback_allowed = (XBOOL)(ppvr_res_content[1].property_value.integer_value);
        is_trailer = (XBOOL)(ppvr_res_content[2].property_value.integer_value);
        is_marketing_video = (XBOOL)(ppvr_res_content[3].property_value.integer_value);
        is_help_video = (XBOOL)(ppvr_res_content[4].property_value.integer_value);
        catchup_start_time = (XULONG)(ppvr_res_content[5].property_value.integer_value);

        if(XTRUE == is_trailer)
        {
            pdl_info->content_type = CONTENT_TYPE_TRAILERS;
        }
        else if(XTRUE == is_marketing_video)
        {
            pdl_info->content_type = CONTENT_TYPE_MARKETING_VIDEO;
        }
        else if(XTRUE == is_help_video)
        {
            pdl_info->content_type = CONTENT_TYPE_HELP_VIDEO;
        }
        else
        {
            pdl_info->content_type = CONTENT_TYPE_NONE;
        }
        pdl_info->event_catchup_starttime = catchup_start_time;
        pdl_info->progressive_playback_option = progressive_playback_allowed;

        xstatus = XSTATUS_OK;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDP_GetPDLEventInfo: ",
                 "xtv_prog_id[%u] is_trailer[%u] is_marketing_video[%u] "
                 "is_help_video[%u] catchup_start_time[%u] "
                 "progressive_playback_allowed[%u] url[%s]",
                 event_locator->loc.xtv_prog_id, is_trailer, is_marketing_video,
                 is_help_video, catchup_start_time, progressive_playback_allowed, pdl_info->url));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "LPSDP_GetPDLEventInfo",
                 "DBP_GetContentProperties() failed, status[0x%X], xtv_prog_id[%u]",
                 dbp_status, event_locator->loc.xtv_prog_id));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPSDP_GetPDLEventInfo", "Exit"));
    return xstatus;
}

#ifdef FEATURE_HEP_BILL_ON_VIEW
SYSTEM_STATUS LPSDP_MakePPVAuxilaryInfo(
                        _in_        LPS_BOOKING_PURCHASE_INFO   *ppv_info,
                        _in_out_    DBP_CONTENT_ELEMENT         *update_content,
                        _out_       XTV_EVENT_REPORTED_VIEWED_INFO      *viewed_info,
                        _in_out_    ULONG                      *len_viewed_info)
{
    LPS_PURCHASE_AUXILIARY_DATA *ppv_aux_data = NULL;
    XTV_EVENT_REPORTED_VIEWED_INFO view_report = {0};
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    GCA_STATUS gstatus = GCA_INVALID_PARAMETERS;
    ULONG report_size = sizeof(view_report);

    if ((NULL != ppv_info) && (DBP_INVALID_PROGRAM_ID != ppv_info->xtv_event_locator.loc.xtv_prog_id))
    {
        ppv_aux_data = &(ppv_info->ppv_aux_data);

        DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                    EMD_PLANNER_PROP_IS_HEP_PURCHASED,
                                    (ppv_aux_data->action_type == LPS_PURCHASE_ACTION_TYPE_HEADEND)? TRUE: FALSE,
                                    update_content->num_of_properties);

        view_report.report_status = (ppv_aux_data->action_type == LPS_PURCHASE_ACTION_TYPE_HEADEND)?
                        HEP_VIEW_REPORT_STATUS_NOT_REPORTED : HEP_VIEW_REPORT_STATUS_INVALID;

        /* Locator need to be passed from caller */
        view_report.offer_id = ppv_aux_data->offer_id;
        view_report.prog_id = ppv_info->xtv_event_locator.loc.xtv_prog_id;
        view_report.padding_bytes = 0x0;

        gstatus = MakeDataCryption(CASM_CRYPTO_OPERATION_TYPE_ENCRYPT,
                                                  ((UBYTE*) &view_report), report_size,
                                                  ((UBYTE*)viewed_info), len_viewed_info);

        if(gstatus == GCA_OK)
        {
                DBP_UPDATE_PRIV_CONTENT_PROP(update_content->content_property,
                                             EMD_PLANNER_PROP_VIEWED_REPORTED,
                                             viewed_info,
                                             *len_viewed_info,
                                             update_content->num_of_properties);

                DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property,
                                            EMD_PLANNER_PROP_OFFER_ID,
                                            ppv_aux_data->offer_id,
                                            update_content->num_of_properties);
                sstatus = DP_API_STATUS_OK;
        }
        else
        {
            sstatus = DP_API_STATUS_NOT_OK;
        }

    }

    return sstatus;
}

GCA_STATUS MakeDataCryption(
        CASM_CRYPTO_OPERATION_TYPE type, UBYTE *in_msg, ULONG in_size, UBYTE *out_msg, ULONG *out_size)
{
    GCA_STATUS gstatus = GCA_INVALID_PARAMETERS;
    CASM_CRYPTO_CONTROL_INFO ctrl_msg = {0};
    CASM_CRYPTO_DATA_INFO data_buffer = {0};
    CASM_CRYPTO_KEY_DATA key_info = {0};

    UBYTE foo_key = 0;

    if((NULL != in_msg) && (0 != in_size) && (NULL != out_msg) && (NULL != out_size)
            && (!(in_size % CASM_SIZE_ALIGNMENT)) && (!((*out_size) % CASM_SIZE_ALIGNMENT)))
    {
        key_info.key_type = CASM_CRYPTO_OPERATION_KEY_TYPE_INDEX;
        key_info.key_length = sizeof(UBYTE);
        key_info.key_data = &foo_key;

        ctrl_msg.operation_type = type;
        ctrl_msg.key_data = &key_info;

        data_buffer.input_data = in_msg;
        data_buffer.input_data_size = in_size;
        data_buffer.output_data = out_msg;
        data_buffer.output_data_size = out_size;

        LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "MakeDataCryption: ",
                                "calling APICasmPerformCrypto gstatus = %u", 0));

        gstatus = APICasmPerformCrypto(&ctrl_msg, &data_buffer);

        LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "MakeDataCryption: ",
                                "completed APICasmPerformCrypto gstatus = %u", gstatus));

    }

    return gstatus;

}
#endif /*FEATURE_HEP_BILL_ON_VIEW*/

