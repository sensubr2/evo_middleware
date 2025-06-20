/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_series.c
 *  \brief LPS Series events
 *
 *  This module is responsible for booking & cancelling the series record booking
 *
 *  \see lpsapi_series.h
 *  \see lps_series.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 *******************************************************************************/
#include <string.h>
#include <stdio.h>

#include "type.h"
#include "device.h"
#include "time.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"
#include "suppress.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

#ifdef FEATURE_PPVR_SUPPORT
#include "system_common.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#endif /* FEATURE_PPVR_SUPPORT */

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_event.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_series.h"
#include "lpsapi_init.h"
#include "lpsapi_list.h"

#include "lps_util.h"
#include "lps_init.h"
#include "lps_signup.h"
#if ((defined PPVR_SERIES_SUPPORTED) || (defined FEATURE_PPVR_SUPPORT))
#include "lps_dp_xctlgser.h"
#else
#include "lps_xctlgser.h"
#endif /* ((defined PPVR_SERIES_SUPPORTED) || (defined FEATURE_PPVR_SUPPORT)) */
#include "lps_event.h"
#include "lps_series.h"
#include "lps_debug.h"
#include "lpsapi_util.h"

#define INVALID_TIME (0)

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/

static XSTATUS DoSeriesBooking(_in_ LOCATOR *xtv_event_locator,
    _out_ XSIGNUP_ID *signup_id);

static void GetSignupDelActionFromCancelOption(_in_ XTV_EVENT_CANCEL_OPTION cancel_option,
    _out_ E_XSIGNUP_DELETION_ACTION *signup_del_action);

/*******************************************************************************
 *                  Public Function Definitions                                *
 ******************************************************************************/

XSTATUS LPS_API_XSeriesBookSeries(_in_ LOCATOR *xtv_event_locator, _out_ XSIGNUP_ID *signup_id)
{
    XSTATUS xstatus = XSTATUS_ERROR ;
    XTV_COLLECTION_INFO xtv_series_info = {0};
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;
    BOOLEAN        ret                       = TRUE;
    LOCATOR        service_locator  = {0};
    LOCATOR        event_loc            = {0};
    if ((xtv_event_locator == NULL) || (LPSSIGNUP_GetSignUpDBState() != XSIGNUP_READY))
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_XSeriesBookSeries ",
            "[ Pre conditions fail ]"));
        return xstatus;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XSeriesBookSeries :", "Entry"));
    LPS_MUTEX_LOCK;
    LPS_API_GetXTVEventSchedulerEventLocator(xtv_event_locator, &event_loc);
    LPS_UTIL_GetServiceLocatorFromEventLocator(&event_loc,&service_locator);
    ret= LPS_API_IsHEVCBookingSupported(&service_locator);
    if (ret == FALSE)
    {
        xstatus = XSTATUS_ERROR;
    }
    else
   {
        xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);
        if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
        {
            /* If the event is already booked as part of series booking avoid recreating
             * and validating of a new signup for the event */

            /* check if event is booked as series or not */
            /* Populate the collection type, which is used as an input for
             * ENGAPIXtvSignupIsEventPartOfCollection()*/
            xtv_series_info.collection_type = XTV_COLLECTION_TYPE_SERIES;

            if(TRUE == LPS_API_XSignupIsEventPartOfCollection(xtv_event_locator, &xtv_series_info))
            {
                /* This case will be true only when we are trying to resume the series
                 * recording */
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XSeriesBookSeries :", "Series is booked, Merge event to series"));
                xstatus = LPS_API_XSeriesMergeEventToSignup(xtv_event_locator,
                            &(xtv_series_info.signup_id));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XSeriesBookSeries ",
                    "[LPS_API_XSeriesMergeEventToSignup xstatus = %d]", xstatus ));

                if ((NULL != signup_id) && (XSTATUS_OK == xstatus))
                {
                    *signup_id = xtv_series_info.signup_id;
                }
            }
            else
            {
                xstatus = DoSeriesBooking(xtv_event_locator, signup_id);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XSeriesBookSeries ",
                    "[ DoSeriesBooking xstatus = %d]", xstatus ));
            }

            LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSeriesBookSeries ",
        "[ Status = %d ]",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XSeriesBookSeries :", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XSeriesDeleteSeries(_in_ XSIGNUP_ID signup_id, _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    E_XSIGNUP_DELETION_ACTION signup_del_type = E_XSIGNUP_DELETION_ACTION_NONE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle =XSIGNUP_LIST_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XSeriesDeleteSeries :", "Entry"));

    if(LPSSIGNUP_GetSignUpDBState() != XSIGNUP_READY)
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_XSeriesDeleteSeries ",
            "[ SignUp DB not ready ]"));
        LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "LPS_API_XSeriesDeleteSeries :", "Exit"));
        return xstatus;
    }

    LPS_MUTEX_LOCK;

    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);

    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
    {
        xstatus = LPSSIGNUP_FindById (xsignup_list_handle, signup_id, &signup_handle);

        if (xstatus == XSTATUS_OK)
        {
            GetSignupDelActionFromCancelOption(cancel_option, &signup_del_type);

            xstatus = LPSSIGNUP_SetPropNumber(xsignup_list_handle, signup_handle,
                E_XSIGNUP_PROP_DELETION_ACTION, signup_del_type);

            /* Delete the sign up */
            if (xstatus == XSTATUS_OK)
            {
                LPSEVENT_ResetDeleteNotifiedToEPGFlag();
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XSeriesDeleteSeries: ",
                    "LPSEVENT_ResetDeleteNotifiedToEPGFlag() as not notified"));

                xstatus = LPSSIGNUP_CommitDeleteItem(xsignup_list_handle, signup_handle);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XSeriesDeleteSeries :",
                    "[LPSSIGNUP_CommitDeleteItem xstatus =%d]",xstatus));
            }
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XSeriesDeleteSeries :",
                "[ LPSSIGNUP_FindById xstatus = %d]", xstatus ));
        }
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
   }/*end if XSTATUS_OK == LPSSIGNUP... */

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XSeriesDeleteSeries :", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XSeriesDeleteSeriesEx(_in_ LOCATOR *group_locator,
    _in_ XTV_CANCEL_OPTION_INFO *cancel_option_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    E_XSIGNUP_DELETION_ACTION signup_del_type = E_XSIGNUP_DELETION_ACTION_NONE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle =XSIGNUP_LIST_ILLEGAL;
    XCHAR buffer_str[BUFFER_STR_SIZE] = {0};
    XULONG id = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XSeriesDeleteSeriesEx :", "Entry"));

    if(LPSSIGNUP_GetSignUpDBState() != XSIGNUP_READY)
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_XSeriesDeleteSeriesEx ",
            "[ SignUp DB not ready ]"));
        LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "LPS_API_XSeriesDeleteSeriesEx :", "Exit"));
        return xstatus;
    }

    LPS_MUTEX_LOCK;
    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);

    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
    {
        if (XTV_EVENT_PREF_SIGNUP == cancel_option_info->cancel_pref)
        {
            xstatus = LPS_API_UTIL_GetSignupIdFromCU(group_locator->content_identifier, &id, sizeof(id));
            if (xstatus == XSTATUS_OK)
            {
                xstatus = LPSSIGNUP_FindById (xsignup_list_handle, id, &signup_handle);
            }
        }
        else if (XTV_EVENT_PREF_SERIES == cancel_option_info->cancel_pref)
        {
            xstatus = LPS_API_UTIL_GetSeriesIdFromCU(group_locator->content_identifier, &id, sizeof(id));
        }

        if (xstatus == XSTATUS_OK)
        {
            GetSignupDelActionFromCancelOption(cancel_option_info->cancel_option, &signup_del_type);

            LPSEVENT_ResetDeleteNotifiedToEPGFlag();

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XSeriesDeleteSeriesEx: ",
                "LPSEVENT_ResetDeleteNotifiedToEPGFlag() as not notified"));

            if (XTV_EVENT_PREF_SIGNUP == cancel_option_info->cancel_pref)
            {
                sprintf((char *)buffer_str, "signup_handle:///[%d]//[%d]", (int)signup_handle.id,signup_handle.row);
            }
            else if (XTV_EVENT_PREF_SERIES == cancel_option_info->cancel_pref)
            {
                sprintf((char *)buffer_str, "series_id:///[%d]", (int)id);

#ifdef ENABLE_EMD_SUPPORT
                if(!SYSTEM_STATUS_IS_OK(DBP_UpdateSeriesEpisodeItem(id)))
                {
                    /* incase of failure, dont break any thing, Only show item update filed is failed for this seris's episode,
                     * that does not mean series deletion failed. this should not happen. but in this error case also,
                     * lets inform xsignup to delete series. It will delete series in background.
                     */
                    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "LPS_API_XSeriesDeleteSeriesEx: ",
                        "DBP_UpdateSeriesEpisodeItem() call failed for series", id));
                }
#endif /* ENABLE_EMD_SUPPORT */
            }

            xstatus = LPSSIGNUP_CommitDeleteItemEx(group_locator,
                                                 xsignup_list_handle,
                                                 buffer_str,
                                                 signup_del_type,
                                                 cancel_option_info->is_explicit_del_req);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XSeriesDeleteSeriesEx :",
                "[LPSSIGNUP_CommitDeleteItemEx xstatus =%d]",xstatus));
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XSeriesDeleteSeriesEx :",
                "[ LPSSIGNUP_FindById xstatus = %d]", xstatus ));
        }
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
   }/*end if XSTATUS_OK == LPSSIGNUP... */

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XSeriesDeleteSeriesEx :", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XSeriesMergeEventToSignup (_in_ LOCATOR *xtv_evt_locator,
    _in_out_ XSIGNUP_ID *signup_id)
{
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XSIGNUP_LIST_HANDLE xsignup_list_handle = XSIGNUP_LIST_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XSeriesMergeEventToSignup :", "Entry"));

    if ((xtv_evt_locator == NULL) ||
        (xtv_evt_locator->loc.xtv_prog_id == XPROGRAM_ID_ILLEGAL) ||
        (LPSSIGNUP_GetSignUpDBState() != XSIGNUP_READY) ||
        (signup_id == NULL))
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "LPS_API_XSeriesMergeEventToSignup ", "[ Pre conditions fail ]"));
        LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "LPS_API_XSeriesMergeEventToSignup :", "Exit"));
        return xstatus;
    }

    LPS_MUTEX_LOCK;

    LPSSIGNUP_GetCleanPrioritizerSignupListHandle();
    xsignup_list_handle = LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);
    if (XSTATUS_OK == LPSSIGNUP_LockXSignupDB(xsignup_list_handle))
    {
        /* case1: If valid signup id is passed by caller */
        if (*signup_id != ILLEGAL_XSIGNUP_ID)
        {
            cat_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
            /* Get the prog handle corresponding to the xprog id */
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(cat_handle,
                        xtv_evt_locator, &prog_handle);
            if (xstatus == XSTATUS_OK)
            {
                xstatus = LPSSIGNUP_FindById(xsignup_list_handle, *signup_id,
                            &signup_handle);

                if(xstatus == XSTATUS_OK)
                {
                    xstatus = LPSXCTLGSER_SetXTVEventSignupHandle(cat_handle,
                        prog_handle, &signup_handle);
                    xstatus |= LPSSIGNUP_OverrideBooking(xsignup_list_handle,
                        cat_handle, signup_handle, prog_handle);
                }
                LPSXCTLGSER_FreeXTVEventProgramHandler(cat_handle, &prog_handle);
            }
        }
        /* case2: If valid signup id is invalid then do series booking also */
        else if(*signup_id == ILLEGAL_XSIGNUP_ID)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XSeriesMergeEventToSignup :", "[ signup_id = ILLEGAL_XSIGNUP_ID ]"));

            xstatus = DoSeriesBooking(xtv_evt_locator, signup_id);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XSeriesMergeEventToSignup : ", "[ xstatus = %d]", xstatus));
        }
        LPSSIGNUP_UNLockXSignupDB(xsignup_list_handle);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XSeriesMergeEventToSignup :", " Status = %d",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XSeriesMergeEventToSignup :", "Exit"));
    return xstatus;
}

/************************* Internal functions to LPS **************************/
XSTATUS LPSXSERIES_SuppressEvent(_in_ LOCATOR *event_locator)
{
    NDS_TIME curr_nds_time = {0};
    XTIME exp_time = {0};
    CRID_INFO crid_info = {0};
    ULONG expiry_seconds = 0;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    STATUS status = ERROR;

    if (event_locator == NULL)
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXSERIES_SuppressEvent ",
            "[event_locator = NULL]"));

        return xstatus;
    }

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, event_locator,
                &program_handle);

    if(xstatus == XSTATUS_OK)
    {
#ifdef ENABLE_EMD_SUPPORT
#ifdef PPVR_SERIES_SUPPORTED
        LPSDP_GetXTVEventCridInfo((event_locator->loc).xtv_prog_id, &crid_info);
#endif
#else
        LPSXCTLGSER_GetXTVEventCridInfo(catalog_handle, program_handle, &crid_info);
#endif

        if(crid_info.upid !=0)
        {
            expiry_seconds = CLIENT_GetXTVSuppressionExpiryTimeInSecs();

            if (expiry_seconds != INVALID_TIME)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXSERIES_SuppressEvent :",
                    "[ CLIENT_GetXTVSuppressionExpiryTimeInSecs expiry_seconds = %d]",
                    expiry_seconds ));

                status=APIGetUtcNdsCurrentTime(&curr_nds_time);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXSERIES_SuppressEvent :",
                    "[APIGetUtcNdsCurrentTime status =%d curr_nds_time = %d]",
                    status, curr_nds_time ));

                status = APIAddSecondsToNdsTime(&curr_nds_time, expiry_seconds);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXSERIES_SuppressEvent :",
                    "[APIAddSecondsToNdsTime status = %d]", status ));

                status = APINdsTimeToAnsiTimeType(&curr_nds_time, &(exp_time.time));
            }
            else
            {
                curr_nds_time.mjd = crid_info.upid_exp_date;
                /*Only MJD value is filled from HE, since expiry of the event should be EOD,
                                23:59:59 is set into MUTC*/
                curr_nds_time.mutc = NUM_SECONDS_IN_A_DAY - 1;
                status = APINdsTimeToAnsiTimeType(&curr_nds_time, &(exp_time.time));
            }

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXSERIES_SuppressEvent :",
                "[ APINdsTimeToAnsiTimeType status = %d exp_time.time =%d]", status,
                exp_time.time));

            xstatus = SUPPRESS_Add(crid_info.upid,&exp_time);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXSERIES_SuppressEvent :",
                "[SUPPRESS_Add xstatus = %d for UPID = %d]",xstatus,crid_info.upid));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXSERIES_SuppressEvent :",
                "Invalid UPID"));
        }
    }
    else
    {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXSERIES_SuppressEvent : ",
                "Failed to get Prog handle"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXSERIES_SuppressEvent ",
        "returns [%d]", xstatus));

    return xstatus;
}

/*******************************************************************************
 *                               STATIC FUNCTIONS                              *
 *******************************************************************************/
static XSTATUS DoSeriesBooking(_in_ LOCATOR *xtv_event_locator, _out_ XSIGNUP_ID *signup_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_SIGNUP_PROP signup_prop = {0};
    XSIGNUP_HANDLE signup_handle = {0};

    signup_prop.collection_type = XTV_COLLECTION_TYPE_SERIES;
    xstatus = LPS_API_XSignupCreateSignupProperties(xtv_event_locator, &signup_prop);
    if(xstatus == XSTATUS_OK)
    {
        /* Do the Sign up */
        xstatus = LPS_API_XSignupValidate(&signup_prop, &signup_handle);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPS_API_XSignupProcessSignupAction(&signup_prop, signup_handle);
        }

        if(xstatus == XSTATUS_OK)
        {
            /* Merge the initiator event to the series */
            xstatus = LPS_API_XSeriesMergeEventToSignup(xtv_event_locator,
                &signup_handle.id);
        }

        /*Here the second condition is being added to get proper signup_id when booking status
        of the event is already booked.
        There is a case when CD tries (thru remoteaction) to book the same series again, engine
        should return SRS status OK with valid signup_id. */
        if ((xstatus == XSTATUS_OK) || (xstatus == XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED))
        {
            *signup_id = signup_handle.id;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "DoSeriesBooking :", "return Status = %d & signup_id = %d ", xstatus, *signup_id));

    return xstatus;
}

static void GetSignupDelActionFromCancelOption(_in_ XTV_EVENT_CANCEL_OPTION cancel_option,
    _out_ E_XSIGNUP_DELETION_ACTION *signup_del_action)
{
    switch (cancel_option)
    {
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "GetSignupDelActionFromCancelOption :",
                "[XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED]"));

            *signup_del_action = E_XSIGNUP_DELETION_ACTION_BOOKED;
            break;

        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "GetSignupDelActionFromCancelOption ",
                "[XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE]"));

            *signup_del_action = E_XSIGNUP_DELETION_ACTION_ALL;
            break;

        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "GetSignupDelActionFromCancelOption :",
                "[XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE]"));

            *signup_del_action = E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY;
            break;
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP: /* for bookings deletion in booking tab excluding signup*/
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "GetSignupDelActionFromCancelOption :",
                "[XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP]"));

            *signup_del_action = E_XSIGNUP_DELETION_ACTION_BOOKED_BUT_SIGNUP;
        break;

        default:
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "GetSignupDelActionFromCancelOption ",
                "[ Unknown cancel_option = %d ]", cancel_option));
            break;
    }
}

