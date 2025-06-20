/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_manrec.c
 *  \brief LPS Manual recording.
 *
 *  This module is responsible for manual recording of an event
 *
 *  \see lpsapi_manrec.h
 *  \see lps_manrec.h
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
#include "xt_t048.h"
#include "xsignup.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apidbm.h"
#include "api_ffs.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

#include "system_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_manrec.h"
#include "lpsapi_list.h"
#include "lpsapi_init.h"
#include "lps_util.h"
#ifdef FEATURE_PPVR_SUPPORT
#include "lps_dp_xctlgser.h"
#else
#include "lps_xctlgser.h"
#endif /* FEATURE_PPVR_SUPPORT */
#include "lps_init.h"
#include "lps_xsetup.h"
#include "lps_signup.h"
#include "lps_manrec.h"
#include "lps_debug.h"
#include "lps_list.h"
#ifdef FEATURE_PPVR_SUPPORT
#include "dp_api.h"
#include "dp_db_planner.h"
#include "lps_dp.h"
#include "lps_dp_book.h"
#endif /* FEATURE_PPVR_SUPPORT */
#include "lps_book.h"



/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define CRID_MANUAL_RECORD_PREFIX   "CRID:///MANUAL/"
#define CRID_END_OF_TYPE            "/"

#define MAX_CRID_SUBSTR (32)
#define FREQUENCY_START_MANREC_CRID (5)

#define CRID_RECURRENCE_TYPE_MONDAY         "MONDAY"
#define CRID_RECURRENCE_TYPE_TUESDAY        "TUESDAY"
#define CRID_RECURRENCE_TYPE_WEDNESDAY      "WEDNESDAY"
#define CRID_RECURRENCE_TYPE_THURSDAY       "THURSDAY"
#define CRID_RECURRENCE_TYPE_FRIDAY         "FRIDAY"
#define CRID_RECURRENCE_TYPE_SATURDAY       "SATURDAY"
#define CRID_RECURRENCE_TYPE_SUNDAY         "SUNDAY"
#define CRID_RECURRENCE_TYPE_EVERYDAY       "EVERYDAY"
#define CRID_RECURRENCE_TYPE_WEEKDAY        "WEEKDAY"
#define CRID_RECURRENCE_TYPE_WEEKEND        "WEEKEND"
#define CRID_RECURRENCE_TYPE_SELECT_DAYS    "SELECTDAYS"

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/


/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/
static void CreateManualRecordCrid(_in_ LOCATOR *service_locator,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,_in_out_ XPUSH_CRID *crid);

static void AddServiceReferenceInManualRecordCrid(_in_ SERVICE_REF *srv_ref,
    _in_out_ XPUSH_CRID *crid);

static void AddFrequencyInManualRecordCrid(_in_ _out_ XPUSH_CRID *crid,
    _in_ MANUAL_RECORD_BOOKING_OPTION *manual_record_option,
    _in_ ANSI_TIME *nds_ansi_tm);

static void AddStartTimeInManualRecordCrid(_in_out_ XPUSH_CRID *crid,
    _in_ MANUAL_RECORD_BOOKING_OPTION *manual_record_option,
    _in_ ANSI_TIME *nds_ansi_tm);

static void AddDurationInManualRecordCrid(_in_out_ XPUSH_CRID *crid,
    _in_ MANUAL_RECORD_BOOKING_OPTION *manual_record_option);

static XSTATUS GetReccuranceManualRecordBookingState(
    _in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XPUSH_CRID *crid,
    _out_ XTV_BOOKING_STATUS *booking_state);

#ifdef FEATURE_PPVR_SUPPORT

static XSTATUS GetOnceManualRecordBookingState(
    _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
    _out_ XTV_BOOKING_STATUS *booking_state,
    _out_ ULONG *xtv_prog_id);

static XSTATUS MakeXTVOnceManualRecordProperties(_in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
                                                 _in_ XTV_BOOKABLE_EVENT *bookable_info,
                                                 XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                                 DBP_CONTENT_ELEMENT *update_content_element);

#else

static XSTATUS GetOnceManualRecordBookingState(
    _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
    _out_ XTV_BOOKING_STATUS *booking_state);

static XSTATUS SetXTVOnceManualRecordProperties(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
    _in_ XTV_BOOKABLE_EVENT *bookable_info);

#endif /* FEATURE_PPVR_SUPPORT */

static void GetManualRecordFrequency(UBYTE *frequency,
    XULONG *manual_record_frequency);

/*******************************************************************************
 *                  Public Function Definitions                                *
 ******************************************************************************/
#ifdef FEATURE_PPVR_SUPPORT

XSTATUS LPS_API_ManrecBookOnceManualRecord(_in_ XTV_BOOKABLE_EVENT *bookable_info,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ LOCATOR *xtv_event_loc,
                                           _out_ XTV_BOOKING_STATUS *booking_state)
{
    XTV_PROGRAM_EVENT_LOCATOR prog_event_loc = {{0}};
    XUSHORT max_allowed_bookings = 0;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR          *loc            = NULL;
    BOOLEAN          ret              = TRUE;
    LOCATOR          service_locator       = {0};
    DBP_CONTENT_ELEMENT update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY update_prop[BOOK_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    XBOOL valid_event_id = XFALSE;
    DVB_EVENT_REF event_ref = {0};
    ULONG xtv_prog_id = DBP_INVALID_PROGRAM_ID;
    STATUS xloc_status = ERROR;
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " LPS_API_ManrecBookOnceManualRecord ", "Entry"));
    LPS_MUTEX_LOCK;

    if ((bookable_info != NULL) &&
        (xtv_booking_option != NULL) &&
        (xtv_event_loc != NULL) &&
        (booking_state != NULL))
    {
        update_content_element.content_property = update_prop;
        update_content_element.num_of_properties = 0U;

        loc = &(bookable_info->event_loc);
        LPS_UTIL_GetServiceLocatorFromEventLocator(loc, &service_locator);
        ret= LPS_API_IsHEVCBookingSupported(&service_locator);
        if (ret == FALSE)
        {
            xstatus = XSTATUS_ERROR;
        }
        else
        {
            xstatus = LPSXSETUP_GetNumberOfAllowedBookings(&max_allowed_bookings);
        }

        if(xstatus == XSTATUS_OK)
        {
            if(LPSLIST_GetNumOfBookingsBasedonPPVFlag(FALSE) >=
                (max_allowed_bookings - EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS))
            {
                *booking_state = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_ManrecBookOnceManualRecord: ",
                    "XTV Booking Status:Exceeds Booking Limit"));

                xstatus = XSTATUS_ERROR;
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo(
                &(bookable_info->event_loc), xtv_booking_option, NULL, &prog_event_loc);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_ManrecBookOnceManualRecord: ",
                "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo:: xstatus:%d", xstatus));
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = GetOnceManualRecordBookingState(&prog_event_loc, booking_state, &xtv_prog_id);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_ManrecBookOnceManualRecord: ",
                "GetOnceManualRecordBookingState:: xstatus:%d, xtv_prog_id = 0x%X", xstatus, xtv_prog_id));
        }

        if(xstatus == XSTATUS_OK)
        {
            /* following properties are similar to LPSXCTLGSER_AddEventToCatalog().
             * except that entry will not be added in xcatalog.
             */
            xloc_status = APIXLocatorEventRead(&(prog_event_loc.xtv_event_locator),
                                               &valid_event_id,
                                               &event_ref);
            if(OK != xloc_status)
            {
                xstatus = XSTATUS_ERROR;
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_ManrecBookOnceManualRecord: ",
                    "APIXLocatorEventRead failed, status = 0x%X", xloc_status));
            }

            DBP_UPDATE_PRIV_CONTENT_PROP(update_content_element.content_property,
                                         EMD_PLANNER_PROP_EVENT_REF,
                                         &event_ref, sizeof(DVB_EVENT_REF),
                                         update_content_element.num_of_properties);

            LPSDP_MakeXTVEventBookingType(xtv_prog_id, xtv_booking_option->event_booking_type,
                                          update_content_element.content_property,
                                          &(update_content_element.num_of_properties));

            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                                        EMD_PLANNER_PROP_EVENT_START_TIME,
                                        prog_event_loc.xtv_event_start_time.time,
                                        update_content_element.num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(update_content_element.content_property,
                                        EMD_PLANNER_PROP_DURATION,
                                        prog_event_loc.xtv_event_duration,
                                        update_content_element.num_of_properties);

            xstatus |= MakeXTVOnceManualRecordProperties(xtv_booking_option,
                                                         bookable_info,
                                                         &prog_event_loc,
                                                         &update_content_element);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_ManrecBookOnceManualRecord: ",
                "SetXTVOnceManualRecordProperties:: xstatus:%d", xstatus));

            if(XSTATUS_OK == xstatus)
            {
                sys_status = DBP_AddContent(&update_content_element,
                                            1U,
                                            &xtv_prog_id);
                if(!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    xstatus = XSTATUS_ERROR;
                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_ManrecBookOnceManualRecord: ",
                        "DBP_AddContent failed, status = 0x%X", sys_status));
                }
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            xtv_event_loc->loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_loc->loc.xtv_prog_id = xtv_prog_id;
        }
        /*Below case is to get proper xtv_event_id when booking status of the event is already booked.
        There is a case when CD tries (thru remoteaction) to book the TBR on same event again,
        engine should return SRS status OK with xtv_event_id. */
        else if ((xstatus == XSTATUS_ERROR) &&
            (*booking_state == XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED))
        {
            xtv_event_loc->loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_loc->loc.xtv_prog_id = xtv_prog_id;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_ManrecBookOnceManualRecord: ", "xstatus:%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_ManrecBookOnceManualRecord: ", "Exit"));
    return xstatus;
}

#else

XSTATUS LPS_API_ManrecBookOnceManualRecord(_in_ XTV_BOOKABLE_EVENT *bookable_info,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ LOCATOR *xtv_event_loc,
                                           _out_ XTV_BOOKING_STATUS *booking_state)
{
    XTV_PROGRAM_EVENT_LOCATOR prog_event_loc = {{0}};
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XUSHORT max_allowed_bookings = 0;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR          *loc            = NULL;
    BOOLEAN          ret              = TRUE;
    LOCATOR          service_locator       = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " LPS_API_ManrecBookOnceManualRecord ", "Entry"));
    LPS_MUTEX_LOCK;

    if ((bookable_info != NULL) &&
        (xtv_booking_option != NULL) &&
        (xtv_event_loc != NULL) &&
        (booking_state != NULL))
    {

        loc = &(bookable_info->event_loc);
        LPS_UTIL_GetServiceLocatorFromEventLocator(loc,&service_locator);
        ret= LPS_API_IsHEVCBookingSupported(&service_locator);
        if (ret == FALSE)
        {
            xstatus = XSTATUS_ERROR;
        }
        else
        {
            xstatus = LPSXSETUP_GetNumberOfAllowedBookings(&max_allowed_bookings);
        }
        if(xstatus == XSTATUS_OK)
        {
            if(LPSLIST_GetNumOfBookingsBasedonPPVFlag(FALSE) >=
                (max_allowed_bookings - EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS))
            {
                *booking_state = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_ManrecBookOnceManualRecord: ",
                    "XTV Booking Status:Exceeds Booking Limit"));

                xstatus = XSTATUS_ERROR;
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo(
                &(bookable_info->event_loc), xtv_booking_option, NULL, &prog_event_loc);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_ManrecBookOnceManualRecord: ",
                "LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo:: xstatus:%d", xstatus));
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = GetOnceManualRecordBookingState(&prog_event_loc, booking_state);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_ManrecBookOnceManualRecord: ",
                "GetOnceManualRecordBookingState:: xstatus:%d", xstatus));
        }

        if(xstatus == XSTATUS_OK)
        {
            catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            xstatus = LPSXCTLGSER_AddEventToCatalog(catalog_handle, &prog_event_loc,
                xtv_booking_option->event_booking_type, &program_handle,
                &(xtv_booking_option->event_ppv_data));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_ManrecBookOnceManualRecord: ",
                "LPSXCTLGSER_AddEventToCatalog:: xstatus:%d", xstatus));
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = SetXTVOnceManualRecordProperties(catalog_handle,
                        program_handle, xtv_booking_option, bookable_info);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_ManrecBookOnceManualRecord: ",
                "SetXTVOnceManualRecordProperties:: xstatus:%d", xstatus));
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_GetXTVEventLocator(catalog_handle,
                program_handle, xtv_event_loc);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_ManrecBookOnceManualRecord : ",
                "LPSXCTLGSER_GetXTVEventLocator:: xstatus:%d", xstatus));
        }
        /*Below case is to get proper xtv_event_id when booking status of the event is already booked.
        There is a case when CD tries (thru remoteaction) to book the TBR on same event again,
        engine should return SRS status OK with xtv_event_id. */
        else if ((xstatus == XSTATUS_ERROR) &&
            (*booking_state == XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED))
        {
            LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle, xtv_event_loc);
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_ManrecBookOnceManualRecord: ", "xstatus:%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_ManrecBookOnceManualRecord: ", "Exit"));
    return xstatus;
}

#endif /* FEATURE_PPVR_SUPPORT */

XSTATUS LPS_API_ManrecBookRecurranceManualRecord(_in_ LOCATOR *service_locator,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ XTV_BOOKING_STATUS *booking_state,
                                                 _out_ XTV_COLLECTION_INFO  *xtv_collection_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUCHAR *title = NULL;
    XULONG title_length = 0;
    XPUSH_CRID crid = {{0}};
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE signup_list_handle = XSIGNUP_LIST_ILLEGAL;
    XTV_SIGNUP_PROP signup_prop = {0};
    XULONG total_signup_booked = 0;
    BOOLEAN          ret   = TRUE;

    if ((booking_state == NULL) || (service_locator == NULL) ||
        (xtv_booking_option == NULL))
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_ManrecBookRecurranceManualRecord ",
            "[ Pre conditions fail ]"));
        return XSTATUS_ERROR;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_ManrecBookRecurranceManualRecord ", "Entry"));
    LPS_MUTEX_LOCK;
    ret= LPS_API_IsHEVCBookingSupported(service_locator);
    if (ret == FALSE)
    {
        xstatus = XSTATUS_ERROR;
    }
    else
    {
        xstatus = LPSSIGNUP_GetNumberOfActiveSignups(&total_signup_booked);
    }
    if (xstatus == XSTATUS_OK)
    {
        if (total_signup_booked >= EPGE_MAX_NUM_COLLECTION_SIGNUP)
        {
            *booking_state = XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT;
            xstatus = XSTATUS_ERROR;
        }
    }

    if (xstatus == XSTATUS_OK)
    {
        CreateManualRecordCrid(service_locator,xtv_booking_option,&crid);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_ManrecBookRecurranceManualRecord: ",
            "CreateManualRecordCrid:: %s", &(crid.buf)));

        LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
        signup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(
                    XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE);

        xstatus = GetReccuranceManualRecordBookingState(signup_list_handle,
                    &crid, booking_state);

        if (xstatus == XSTATUS_OK)
        {
            xstatus = XSIGNUP_Add(signup_list_handle, &crid, &signup_handle);
            if ((xstatus == XSTATUS_OK) && (signup_handle.id != XSIGNUP_ILLEGAL_ID))
            {
                title = xtv_booking_option->manual_record_option.manual_record_title;
                APIStrLen(title, (USHORT *)&title_length);
                APIStrnCpy((UBYTE *)&(signup_prop.collection_name),
                    (const UBYTE *)title, (USHORT)title_length);

                signup_prop.pin_protected = xtv_booking_option->event_disk_store_type;
                signup_prop.num_content =
                    xtv_booking_option->manual_record_option.number_of_recordings_on_disk;

                signup_prop.collection_type = XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE;
                signup_prop.collection_exp_date =
                    xtv_booking_option->manual_record_option.manual_record_end_time;

                signup_prop.manual_record_frequency =
                    xtv_booking_option->manual_record_option.manual_record_frequency;

                signup_prop.manual_record_select_days =
                    xtv_booking_option->manual_record_option.manual_record_select_days;

                 /*Added for folder support*/
                signup_prop.folder_id = xtv_booking_option->folder_id;
                xstatus = LPS_API_XSignupCreateSignupProperties(service_locator,
                            &signup_prop);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_ManrecBookRecurranceManualRecord: ",
                    "LPS_API_XSignupCreateSignupProperties:: xstatus:%d", xstatus));
            }
            if (xstatus == XSTATUS_OK)
            {
                xstatus = LPS_API_XSignupProcessSignupAction(&signup_prop,
                            signup_handle);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_ManrecBookRecurranceManualRecord: ",
                    "LPS_API_XSignupProcessSignupAction:: xstatus:%d", xstatus));

                if ((xstatus == XSTATUS_OK) && (xtv_collection_info != NULL))
                {
                    xtv_collection_info->signup_id = signup_handle.id;
                    xtv_collection_info->collection_type =
                                XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE;

                    xstatus  = LPS_API_XSignupGetCollectionInfo(xtv_collection_info);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_ManrecBookRecurranceManualRecord: ",
                        "LPS_API_XSignupGetCollectionInfo:: xstatus:%d", xstatus));
                }
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ManrecBookRecurranceManualRecord: ",
        "xstatus:%d", xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " LPS_API_ManrecBookRecurranceManualRecord: ", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_ManrecGetManualRecordFrequency(_in_ UBYTE *crid, _out_ XULONG *manual_record_frequency)
{
    USHORT crid_length = 0;
    USHORT start_index = 0;
    USHORT count = 0;
    UBYTE frequency[MAX_CRID_SUBSTR] = {0};
    USHORT freq_index = 0;

    if ((manual_record_frequency == NULL) || (crid == NULL) ||
        (crid[0] == '\0'))
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "LPS_API_ManrecGetManualRecordFrequency", "Invalid parameters passed."));
        return XSTATUS_ERROR;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_ManrecGetManualRecordFrequency", "Entry"));
    LPS_MUTEX_LOCK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_ManrecGetManualRecordFrequency: ", "crid: [%s]", crid));

    *manual_record_frequency = MANUAL_RECORD_FREQUENCY_ONCE;

    APIStrLen((const UBYTE *) crid, &crid_length);
    /* To read the frequency from the following crid
     * CRID:///MANUAL/<service_ref>/[/<recurrence>]/<first_date>/<start_time>/<duration>
     * first need to parse the crid till frequency start. */
    for (start_index = 0;
        ((start_index < crid_length) && (start_index < XPUSH_CRID_BUF_SIZE))&&
            (count < FREQUENCY_START_MANREC_CRID);
        start_index++)
    {
        if (crid[start_index] == '/' )
        {
            count++;
        }
    }

    /* To copy the frequency from Crid */
    while ((start_index < XPUSH_CRID_BUF_SIZE)
        && (crid[start_index] != '/')
        && (freq_index < (MAX_CRID_SUBSTR - 1)))
    {
        frequency[freq_index++] = crid[start_index++];
    }

    frequency[freq_index] = '\0';

    GetManualRecordFrequency(frequency, manual_record_frequency);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_ManrecGetManualRecordFrequency:: ",
        "manual_record_frequency: [%d]", *manual_record_frequency));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_ManrecGetManualRecordFrequency", "Exit"));

    return XSTATUS_OK;
}

/************************* Internal functions to AppEngine ***************************/

/* The call back function to add the service name and channel number for recurrence
 * Manual Record event has been removed as this properties will be updated on
 * program added notification. CQ 636515*/
XSTATUS LPSMANREC_GetXTVEventManualRecordFrequencyFromCrid(_in_ XSIGNUP_HANDLE xsignup_handle,
    _out_ XULONG *manual_record_frequency)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT crid_length = 0;
    USHORT start_index = 0;
    USHORT count = 0;
    UBYTE frequency[MAX_CRID_SUBSTR] = {0};
    USHORT freq_index = 0;
    UBYTE crid[XPUSH_CRID_BUF_SIZE] = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPSMANREC_GetXTVEventManualRecordFrequencyFromCrid", "Entry"));

    if((manual_record_frequency != NULL) &&
        (xsignup_handle.id != XSIGNUP_ILLEGAL_ID))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_ONCE;

        xstatus = LPSSIGNUP_GetCrid(&xsignup_handle,
            XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE, crid);

        if(xstatus == XSTATUS_OK)
        {
            APIStrLen((const UBYTE *) crid, &crid_length);
            /* To read the frequency from the following crid
             * CRID:///MANUAL/<service_ref>/[/<recurrence>]/<first_date>/<start_time>/<duration>
             * first need to parse the crid till frequency start*/
            for(start_index = 0;
            ((start_index < crid_length) && (start_index < XPUSH_CRID_BUF_SIZE))&&
                (count < FREQUENCY_START_MANREC_CRID) ;
            start_index++)
            {
                if(crid[start_index] == '/' )
                {
                    count++;
                }
            }
            /*To copy the frequency from Crid*/
            while((start_index < XPUSH_CRID_BUF_SIZE)
                && (crid[start_index] != '/')
                && (freq_index < (MAX_CRID_SUBSTR - 1)))
            {
                frequency[freq_index++] = crid[start_index++];
            }

            frequency[freq_index] = '\0';
            GetManualRecordFrequency(frequency,manual_record_frequency);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSMANREC_GetXTVEventManualRecordFrequencyFromCrid:: ",
        "manual_record_frequency::%d",*manual_record_frequency));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPSMANREC_GetXTVEventManualRecordFrequencyFromCrid", "Exit"));
    return xstatus;
}

XSTATUS LPSMANREC_GetXTVEventManualRecordServiceLocatorFromCrid( _in_ XSIGNUP_HANDLE *xsignup_handle,
    _out_ LOCATOR *srv_loc)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE crid[XPUSH_CRID_BUF_SIZE] = {0};

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSMANREC_GetXTVEventManualRecordServiceLocatorFromCrid ",
        "XPUSH_CRID_BUF_SIZE = %d",XPUSH_CRID_BUF_SIZE));

    if ((srv_loc != NULL) && (xsignup_handle != NULL) &&
        (xsignup_handle->id != XSIGNUP_ILLEGAL_ID))
    {
        xstatus = LPSSIGNUP_GetCrid(xsignup_handle,
                    XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE, crid);

        if (xstatus == XSTATUS_OK)
        {
            /*To read the service referance from the following
              crid CRID:///MANUAL/<service_ref>/[/<recurrence>]/<first_date>/<start_time>/<duration>
              first need to parse the crid till service ref  start*/

             sscanf((const char *) crid, "CRID:///MANUAL/%04hX%04hX%04hX/",
                    &(srv_loc->loc.srv_ref.service_id),
                    &(srv_loc->loc.srv_ref.original_network_id),
                    &(srv_loc->loc.srv_ref.transport_stream_id));

            srv_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPSMANREC_GetXTVEventManualRecordServiceLocatorFromCrid:: ",
                "SrvID:::%d TsID::%d NId:: %d", srv_loc->loc.srv_ref.service_id,
                srv_loc->loc.srv_ref.transport_stream_id,
                srv_loc->loc.srv_ref.original_network_id));
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSMANREC_GetXTVEventManualRecordServiceLocatorFromCrid:: ",
        "xstatus::%d",xstatus));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPSMANREC_GetXTVEventManualRecordServiceLocatorFromCrid", "Exit"));

    return xstatus;
}

/**************************** static function definition **********************/
/*function to create the crid for Recurrence Manual Record*/
static void CreateManualRecordCrid(_in_ LOCATOR *service_locator,
                                   _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
                                   _in_out_ XPUSH_CRID *crid)
{
    ANSI_TIME       nds_ansi_tm         = {0};

    LPS_UTIL_ConvertAnsiTimeToAnsiTM(
        (ULONG)xtv_booking_option->manual_record_option.manual_record_start_time,
        &nds_ansi_tm);

    /* Insert the CRID type :: CRID://MANUAL/ */
    sprintf((char*)crid->buf, "%s",CRID_MANUAL_RECORD_PREFIX);

    /* Now build up the channel reference ::CRID://MANUAL/<service_ref>/ */
    AddServiceReferenceInManualRecordCrid(&(service_locator->loc.srv_ref), crid);

    /* Now build up recurrence :: CRID://MANUAL/<service_ref>/[/<recurrence>]/ */
    AddFrequencyInManualRecordCrid(crid,&(xtv_booking_option->manual_record_option),
        &nds_ansi_tm);

    /* Start time in the CRID ::
     * CRID: //MANUAL/<service_ref>/[/<recurrence>]/<first_date>/<start_time> */
    AddStartTimeInManualRecordCrid(crid, &(xtv_booking_option->manual_record_option),
        &nds_ansi_tm);

    /* Duration in the CRID ::
     * CRID://MANUAL/<service_ref>/[/<recurrence>]/<first_date>/<start_time>/<duration>*/
    AddDurationInManualRecordCrid(crid, &(xtv_booking_option->manual_record_option));

    /*NULL terminator*/
    crid->buf[CRID_BUF_SIZE - 1] = '\0';
}

/*function to add the Service Reference In Manual Record Crid*/
static void AddServiceReferenceInManualRecordCrid(_in_ SERVICE_REF *srv_ref, _in_out_ XPUSH_CRID *crid)
{
    UBYTE           sub_str[MAX_CRID_SUBSTR] = {0};

    sprintf((char *) sub_str, "%04hX%04hX%04hX",srv_ref->service_id,
            srv_ref->original_network_id,srv_ref->transport_stream_id);

    strcat((char*) crid->buf, (char*) sub_str);
    strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);
}

/*function to add the Frequency In Manual Record Crid*/
static void AddFrequencyInManualRecordCrid(_in_out_ XPUSH_CRID *crid,
                                           _in_ MANUAL_RECORD_BOOKING_OPTION *manual_record_option,
    _in_ ANSI_TIME *nds_ansi_tm)
{

    if(manual_record_option->manual_record_frequency == MANUAL_RECORD_FREQUENCY_DAILY)
    {
        strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_EVERYDAY);
    }
    else if((manual_record_option->manual_record_frequency == MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY) ||
            (manual_record_option->manual_record_frequency == MANUAL_RECORD_FREQUENCY_SUNDAY_TO_THURSDAY))
    {
        strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_WEEKDAY);
    }
    else if(manual_record_option->manual_record_frequency == MANUAL_RECORD_FREQUENCY_WEEKEND)
    {
        strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_WEEKEND);
    }
    else if(manual_record_option->manual_record_frequency == MANUAL_RECORD_FREQUENCY_WEEKLY)
    {
        switch(nds_ansi_tm->tm_wday)
        {
            case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_SUNDAY:
                strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_SUNDAY);
                break;

            case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_MONDAY:
                strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_MONDAY);
                break;

            case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_TUESDAY:
                strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_TUESDAY);
                break;

            case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_WEDNESDAY:
                strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_WEDNESDAY);
                break;

            case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_THURSDAY:
                strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_THURSDAY);
                break;

            case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_FRIDAY:
                strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_FRIDAY);
                break;

            case MANUAL_RECORD_FREQUENCY_WEEKLY_DAY_SATURDAY:
                strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_SATURDAY);
                break;

            default:
                break;
        }
    }
    else if (manual_record_option->manual_record_frequency == MANUAL_RECORD_FREQUENCY_SELECT_DAYS)
    {
        strcat((char*) crid->buf, (char*) CRID_RECURRENCE_TYPE_SELECT_DAYS);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AddFrequencyInManualRecordCrid :",
            "crid->buf [%s]", crid->buf));
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AddFrequencyInManualRecordCrid : ",
            "wrong frequency"));
    }
    strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);
}

/* function to add thee Start time in Manual Record Crid in following format
 * "month"+" day of month"+"/"+"hours"+"minute" */
static void AddStartTimeInManualRecordCrid(_in_out_ XPUSH_CRID *crid,
                                           _in_ MANUAL_RECORD_BOOKING_OPTION *manual_record_option,
                                           _in_ ANSI_TIME *nds_ansi_tm)
{
    UBYTE       sub_str[MAX_CRID_SUBSTR]    = {0};

    /* One is added in month because in ANSI month start from 0-11 and XTV expects
     * as 1-12*/
    sprintf ((char*)sub_str, "%02d%02d",(nds_ansi_tm->tm_mon + 1), nds_ansi_tm->tm_mday);
    strcat ((char*) crid->buf, (char*) sub_str);
    strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);

    sprintf ((char*)sub_str, "%02d%02d", nds_ansi_tm->tm_hour, nds_ansi_tm->tm_min);
    strcat ((char*) crid->buf, (char*) sub_str);
    strcat((char*) crid->buf, (char*) CRID_END_OF_TYPE);
}

/*function to add the Duration In Manual Record Crid*/
static void AddDurationInManualRecordCrid(_in_out_ XPUSH_CRID *crid,
                                          _in_ MANUAL_RECORD_BOOKING_OPTION *manual_record_option)
{
    UBYTE   sub_str[MAX_CRID_SUBSTR]    = {0};
    XULONG  duration                    = 0;

    /*Need to set the duration in Minute*/
    duration = (manual_record_option->manual_record_duration )/
                (NUM_MILLISECOND_IN_A_MINUTE);
    sprintf( (char*) sub_str, "%04ld", duration);
    strcat ((char*) crid->buf, (char*) sub_str);
}

/*function to Get Reccurance Manual Record Booking State*/
static XSTATUS GetReccuranceManualRecordBookingState( _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                      _in_ XPUSH_CRID *crid,
                                                      _out_ XTV_BOOKING_STATUS *booking_state)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    XSIGNUP_HANDLE      signup_handle       = XSIGNUP_ILLEGAL_HANDLE;

    xstatus = XSIGNUP_FindByCrid (signup_list_handle, &signup_handle, crid);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetReccuranceManualRecordBookingState:: ",
        "XSIGNUP_FindByCrid:: xstatus::%d", xstatus));

    if((xstatus == XSTATUS_OK) && (signup_handle.id != XSIGNUP_ILLEGAL_ID))
    {
        *booking_state = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
        xstatus = XSTATUS_ERROR;
    }
    else if(xstatus == W_XSIGNUP_NO_ITEM)
    {
        xstatus = XSTATUS_OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetReccuranceManualRecordBookingState:: ",
        "*booking_state:%d, xstatus:%d", *booking_state, xstatus));

    return xstatus;
}

#ifdef FEATURE_PPVR_SUPPORT

/*function to Get Once Manual Record Booking State*/
static XSTATUS GetOnceManualRecordBookingState( _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
    _out_ XTV_BOOKING_STATUS *booking_state,
    _out_ ULONG *xtv_prog_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG program_id = DBP_INVALID_PROGRAM_ID;

    xstatus = LPSDP_GetXTVEventProgramIDFromLoc(prog_event_loc,
                                                XTRUE,
                                                &program_id);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetOnceManualRecordBookingState: ",
        ":LPSDP_GetXTVEventProgramIDFromLoc:: xstatus::%d", xstatus));

    if((xstatus == XSTATUS_OK) && (program_id != DBP_INVALID_PROGRAM_ID))
    {
        *booking_state  = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
        *xtv_prog_id = program_id;
        xstatus = XSTATUS_ERROR;
    }
    else if(xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF)
    {
        xstatus = XSTATUS_OK;
    }
    else
    {
        xstatus = XSTATUS_ERROR;
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetOnceManualRecordBookingState: ",
            "Unknown Error from LPSDP_GetXTVEventProgramIDFromLoc"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetOnceManualRecordBookingState: ",
        " xstatus",xstatus));
    return xstatus;
}


/*function to Set XTV Once Manual Record Properties*/
static XSTATUS MakeXTVOnceManualRecordProperties(_in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
                                                 _in_ XTV_BOOKABLE_EVENT *bookable_info,
                                                 XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                                 DBP_CONTENT_ELEMENT *update_content_element)
{
    XSTATUS xstatus = XSTATUS_OK;
    XULONG title_length = 0;
    XUCHAR *title = NULL;
    LONG utc_offsetc_seconds = 0;
    NDS_TIME nds_start_time = {0};
    XULONG time_to_start = 0;
    XLONG booking_offset = INVALID_UTC_BOOKING_TIME_OFFSET;
#ifdef ENABLE_FORM_TBR_TITLE_IN_MW
    XULONG manual_record_frequency= MANUAL_RECORD_FREQUENCY_ONCE;

    xstatus = LPSDP_FormTBRTitle(bookable_info->service_info.pseudo_ch,prog_event_loc->xtv_event_start_time.time,
                                manual_record_frequency,xtv_booking_option->manual_record_option.manual_record_title);
    title = xtv_booking_option->manual_record_option.manual_record_title;
#else
    title = xtv_booking_option->manual_record_option.manual_record_title;
#endif
    APIStrLen(title, (USHORT *)&title_length);
    LPSDP_MakeXTVEventName(title,
                           title_length,
                           update_content_element->content_property,
                           &(update_content_element->num_of_properties));

    DBP_UPDATE_INT_CONTENT_PROP(update_content_element->content_property,
                                EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY,
                                xtv_booking_option->event_booking_priority,
                                update_content_element->num_of_properties);

    /* We are not setting booking-type here unlike EMD =OFF builds. reason being
     * in legacy first we add man-record entry first and then we update all the
     * properties using setXTVOnceManualRecordProperties(). But with EMD-ON we
     * add man-record entry with properties updated in one shot. So in caller
     * of this function itself we are updating booking_type.
     */

    DBP_UPDATE_INT_CONTENT_PROP(update_content_element->content_property,
                                EMD_PLANNER_PROP_KEEP_FLAG,
                                xtv_booking_option->event_disk_store_type,
                                update_content_element->num_of_properties);

    if(xtv_booking_option->event_disk_partition_type == XQUOTA_ID_USER)
    {
        DBP_UPDATE_INT_CONTENT_PROP(update_content_element->content_property,
                                    EMD_PLANNER_PROP_DISK_QUOTA_ID,
                                    xtv_booking_option->event_disk_partition_type,
                                    update_content_element->num_of_properties);
    }

    DBP_UPDATE_INT_CONTENT_PROP(update_content_element->content_property,
                                EMD_PLANNER_PROP_IS_SCHEDULE_AVAILABLE,
                                XTRUE,
                                update_content_element->num_of_properties);

    LPSDP_MakeXTVBookingServiceInfoProperties(&(bookable_info->service_info),
                                              &(bookable_info->ext_service_info),
                                              update_content_element
                                             );

    time_to_start = prog_event_loc->xtv_event_start_time.time;
    APIAnsiTimeTypeToNdsTime(&time_to_start, &nds_start_time);

    /*Get the local time offset in seconds for the start time*/
    if(OK == APIGetLocalTimeOffsetAtUTCTime(&nds_start_time, &utc_offsetc_seconds))
    {
        /* XTV expects offset in mili seconds */
        booking_offset = (utc_offsetc_seconds == INVALID_UTC_BOOKING_TIME_OFFSET) ?
            utc_offsetc_seconds : (utc_offsetc_seconds * NUMBER_OF_MILLISECONDS_PER_SEC);

        DBP_UPDATE_INT_CONTENT_PROP(update_content_element->content_property,
                                    EMD_PLANNER_PROP_UTC_OFFSET_AT_START_TIME,
                                    booking_offset,
                                    update_content_element->num_of_properties);
    }

     /* CQ636515 - Setting the catalog property as all the properties required
      * by EPG are set.*/
     DBP_UPDATE_INT_CONTENT_PROP(update_content_element->content_property,
                                 EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED,
                                 XTRUE,
                                 update_content_element->num_of_properties);

    return xstatus;
}

#else

/*function to Get Once Manual Record Booking State*/
static XSTATUS GetOnceManualRecordBookingState( _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
    _out_ XTV_BOOKING_STATUS *booking_state)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;

    catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
    xstatus = LPSXCTLGSER_SetXTVCatalogFilterAndSort(catalog_handle,
                E_XFILTER_HIDDEN,E_XSORT_NONE);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_FindEventInCatalog(catalog_handle,
                    prog_event_loc, &program_handle);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetOnceManualRecordBookingState: ",
            ":LPSXCTLGSER_FindEventInCatalog:: xstatus::%d", xstatus));
        if((xstatus == XSTATUS_OK) && (program_handle != XPROGHANDLE_ILLEGAL))
        {
            *booking_state  = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
            xstatus = XSTATUS_ERROR;
        }

        else if(xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF)
            {
                xstatus = XSTATUS_OK;
            }
        else
        {
            xstatus = XSTATUS_ERROR;
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetOnceManualRecordBookingState: ",
                "Unknown Error from LPSXCTLGSER_FindEventInCatalog"));
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetOnceManualRecordBookingState: ",
        " xstatus",xstatus));

    return xstatus;
}

/*function to Set XTV Once Manual Record Properties*/
static XSTATUS SetXTVOnceManualRecordProperties(_in_ XCATHANDLE catalog_handle,
                                                _in_ XPROGHANDLE program_handle,
                                                _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
                                                _in_ XTV_BOOKABLE_EVENT *bookable_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG title_length = 0;
    XUCHAR *title = NULL;
    LONG utc_offsetc_seconds = 0;
    NDS_TIME nds_start_time = {0};
    XULONG time_to_start = 0;

    title = xtv_booking_option->manual_record_option.manual_record_title;
    APIStrLen(title, (USHORT *)&title_length);

    /* Finish the Sign up process which has been initiated */

    xstatus = LPSXCTLGSER_SetXTVEventName(catalog_handle, program_handle,
                title, title_length);

    xstatus |= LPSXCTLGSER_SetXTVEventBookingPriority(catalog_handle, program_handle,
                 xtv_booking_option->event_booking_priority);

xstatus |= LPSXCTLGSER_SetXTVEventBookingType(catalog_handle, program_handle,
                                                xtv_booking_option->event_booking_type);

    xstatus |= LPSXCTLGSER_SetXTVEventDiskStorageType(catalog_handle, program_handle,
                (XBOOL)xtv_booking_option->event_disk_store_type);

    xstatus |= LPSXCTLGSER_SetXTVEventDiskPartitionType(catalog_handle, program_handle,
                xtv_booking_option->event_disk_partition_type);

    xstatus |= LPSXCTLGSER_SetXTVEventScheduleInfoAvailable(catalog_handle,
                program_handle,XTRUE);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = LPSBOOK_SetXTVBookingServiceInfoProperties(catalog_handle, program_handle,
                      &bookable_info->service_info, &bookable_info->ext_service_info);
    }
    /* ULive01503644: Wrong display of event start time for TBR "Once" Booking when Future DST is Available */
    /*Get the start time in UTC for the TBR booking once*/
    xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle, program_handle, &time_to_start);
    if(xstatus == XSTATUS_OK)
    {
        APIAnsiTimeTypeToNdsTime(&time_to_start, &nds_start_time);
        /*Get the local time offset in seconds for the start time*/
        if(OK == APIGetLocalTimeOffsetAtUTCTime(&nds_start_time, &utc_offsetc_seconds))
        {
            xstatus |= LPSXCTLGSER_SetXTVEventBookingTimeOffset(catalog_handle,
                            program_handle, (XLONG)utc_offsetc_seconds);
        }
    }
    if(xstatus == XSTATUS_OK)
    {

         /* CQ636515 - Setting the catalog property as all the properties required
          * by EPG are set.*/
        LPSXCTLGSER_SetXTVEventPropsUpdatedValue(catalog_handle, program_handle, XTRUE);
    }
    return xstatus;
}

#endif /* FEATURE_PPVR_SUPPORT */

static void GetManualRecordFrequency(UBYTE *frequency, XULONG *manual_record_frequency)
{
    BOOLEAN     compare = FALSE;

    if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_EVERYDAY,
       (const UBYTE *) frequency, &compare)==OK)&&
       (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_DAILY;
    }

    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_WEEKDAY,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY;
    }

    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_SUNDAY,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_WEEKLY;
    }

    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_WEEKEND,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_WEEKEND;
    }

    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_MONDAY,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_WEEKLY;
    }

    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_TUESDAY,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_WEEKLY;
    }

    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_WEDNESDAY,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_WEEKLY;
    }

    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_THURSDAY,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_WEEKLY;
    }

    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_FRIDAY,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_WEEKLY;
    }

    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_SATURDAY,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_WEEKLY;
    }
    else if((APIStrCmp((const UBYTE *) CRID_RECURRENCE_TYPE_SELECT_DAYS,
            (const UBYTE *) frequency, &compare)==OK)&&
            (compare == TRUE))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetManualRecordFrequency: ",
            ": MANUAL_RECORD_FREQUENCY_SELECT_DAYS"));
        *manual_record_frequency = MANUAL_RECORD_FREQUENCY_SELECT_DAYS;
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetManualRecordFrequency : ",
            "unknown CRID "));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetManualRecordFrequency:",
        " frequency::%d", *manual_record_frequency));
}

