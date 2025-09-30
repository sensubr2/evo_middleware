/*
 * Copyright (c) NDS Limited 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemalarm.h"
#include "systemutil_xml.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_ixml.h"

#include "ums_srs_ssm.h"
#include "ums_srs_thread.h"
#include "ums_srs_priv.h"
#include "ums_srss.h"
#include "ums_srs_lastchange.h"
#include "ums_srs.h"

#include "ums_srs_state.h"



/*****************/
/* Local Defines */
/*****************/

/** Minimum period between sending LastChange events */
#define LAST_CHANGE_EVENT_PERIOD_MS (200u)


/*****************
 * Local types   *
 *****************/

enum update_type
{
    INSERT_BOOKINGS,
    DELETE_BOOKINGS,
    MODIFY_BOOKINGS,
    INSERT_SIGNUPS,
    DELETE_SIGNUPS,
    MODIFY_SIGNUPS
};

typedef SYSTEM_STATUS (*last_change_mod_fn)(SYSTEMUTIL_XML_Document_t doc,
                                            const UMS_String srs_id,
                                            uint32_t update_id);

struct update_details
{
    enum update_type update_type;
    uint32_t update_id;
    UMS_CAT_LIST_HANDLE list;
    uint32_t num_in_list;
};


/*******************/
/* Local Variables */
/*******************/

/** Keeps track of StateUpdateID */
static uint32_t f_state_update_id = 0u;

/** Alarm handle for LastChange events */
static SYSTEMALARM_ALARM_HANDLE f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;

/** LastChange document */
static SYSTEMUTIL_XML_Document_t f_last_change_doc = NULL;

/** true if state module has been initialised */
static bool f_srss_st_init = false;

/** LastChange state variable name */
static const char *f_last_change_state_var = "LastChange";

/*******************/
/* Local Functions */
/*******************/

/**
 * Callback function to post timer fired event.
 *
 * @param[in] handle - timer handle.
 *
 * @param[in] user_data_handle - handle for user data (not used).
 */
static void timerCallback(SYSTEMALARM_ALARM_HANDLE handle,
                          uint32_t user_data_handle)
{
    UMS_DECLARE_FN();

    if (handle == f_updateAlarmHdl)
    {
        SYSTEM_STATUS status;

        status = UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_LAST_CHANGE, NULL, 0u);
        if (status != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to post message to SRSS thread"));
        }
    }
    else
    {
        UMS_LOG_ERROR(("Timer handle not recognised (exp 0x%08x, actual 0x%08x",
                f_updateAlarmHdl, handle));
    }
}


/** Starts the update timer. */
static void startUpdateTimer(void)
{
    SYSTEMALARM_ALARM_INFO alarm_info;

    UMS_DECLARE_FN();

    if (f_updateAlarmHdl != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        UMS_LOG_INFO(("State variable timer in progress, nothing to do."));
    }
    else
    {
        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.timeout = LAST_CHANGE_EVENT_PERIOD_MS;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.user_data = (uint32_t)NULL;
        alarm_info.alarm_data.rel_info.callback = timerCallback;

        if (!SYSTEM_STATUS_IS_OK(SYSTEMALARM_Set(&alarm_info,
                                                 &f_updateAlarmHdl)))
        {
            UMS_LOG_ERROR(("Failed to set update alarm."));
            f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }
    }
}

/* Sends updated LastChange document */
static void sendLastChangeDoc(void)
{
    UMS_String value;
    UMS_DECLARE_FN();

    /* LastChange is XML doc. This must be escaped before passing to SSM */
    value = UMS_IXML_DocumentToString(f_last_change_doc);

    if (value != NULL)
    {
        if (UMS_SRSS_SSM_UpdateStateVars(1u,
                                         &f_last_change_state_var,
                                         (const char **)&value) == UMS_STATUS_OK)
        {
            UMS_LOG_INFO(("LastChange updated"));
        }
        else
        {
            UMS_LOG_ERROR(("Failed to event LastChange"));
        }

        UMS_IXML_FreeUMS_String(value);
    }

    (void) SYSTEMUTIL_XML_Document_free(f_last_change_doc);
    f_last_change_doc = NULL;

    /* create new document for next update */
    if (UMS_SRSS_LC_Create(&f_last_change_doc) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to create LastChange document"));
    }
}

/** Adds the appropriate <RecordSchedule> elements to the LastChange
 * document.
 *
 * @param[in] booking_type - identifies whether this item is a single
 * booking or part of a series.
 *
 * @param[in] update_id - update ID associated with this change.
 *
 * @param[in] id - Booking or signup id.
 *
 * @param[in] rs_update - function to add the appropriate
 * RecordSchedule element.
 */
static void UpdateLastChangeDocRS(enum UMS_CAT_BookingType booking_type,
                                  uint32_t update_id,
                                  uint32_t id,
                                  last_change_mod_fn rs_update)
{
    char rs_obj_id[UMS_SRS_OBJ_ID_BUFF_LEN];
    bool is_signup = true;

    UMS_DECLARE_FN();

    if (booking_type == UMS_CAT_BT_SINGLE_BOOKING)
    {
        is_signup = false;
    }

    if (UMS_SRSS_GetRecordScheduleID(id,
                                     is_signup,
                                     rs_obj_id,
                                     sizeof(rs_obj_id)) == UMS_STATUS_OK)
    {

        if (rs_update(f_last_change_doc,
                      (UMS_String)rs_obj_id,
                      update_id) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to add %s", rs_obj_id));
        }
    }
    else
    {
        UMS_LOG_ERROR(("UMS_SRSS_GetRecordScheduleID failed"));
    }
}

/** Adds the appropriate <RecordTask> elements to the LastChange
 * document.
 *
 * @param[in] update_id - update ID associated with this change.
 *
 * @param[in] booking_id - booking id.
 *
 * @param[in] rt_update - function to add the appropriate RecordTask
 * element.
 */
static void UpdateLastChangeDocRT(uint32_t update_id,
                                  uint32_t booking_id,
                                  last_change_mod_fn rt_update)
{
    char rt_obj_id[UMS_SRS_OBJ_ID_BUFF_LEN];

    UMS_DECLARE_FN();

    if (UMS_SRSS_GetRecordTaskID(booking_id,
                                 rt_obj_id,
                                 sizeof(rt_obj_id)) == UMS_STATUS_OK)
    {
        if (rt_update(f_last_change_doc,
                      (UMS_String)rt_obj_id,
                      update_id) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to add %s", rt_obj_id));
        }
    }
}

/** Add an RecordSchedule entry to the LastChange document for each
 * signup.
 *
 * @param[in] update_id - Update ID associated with this change.
 *
 * @param[in] list - list of signups which have changes.
 *
 * @param[in] n_signups - Number of signups in the list.
 *
 * @param[in] rs_update - Function to format changed RecordSchedules.
 */
static void UpdateSignups(enum update_type update_type,
                          uint32_t update_id,
                          UMS_CAT_LIST_HANDLE list,
                          uint32_t n_signups)

{
    uint32_t idx;
    uint32_t signup_id;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    last_change_mod_fn rs_update;
    UMS_DECLARE_FN();

    for (idx = 0u; idx < n_signups; idx++)
    {
        if (cat_cbs->get_signup_id_cb(list, idx, &signup_id) == UMS_CAT_STATUS_OK)
        {
            if (update_type == INSERT_SIGNUPS)
            {
                rs_update = UMS_SRSS_LC_RSAdd;
            }
            else if (update_type == DELETE_SIGNUPS)
            {
                rs_update = UMS_SRSS_LC_RSDel;
            }
            else /* MODIFY_SIGNUPS */
            {
                rs_update = UMS_SRSS_LC_RSMod;
            }

            /* All signups are RecordSchedules */
            UpdateLastChangeDocRS(UMS_CAT_BT_PART_OF_SIGNUP,
                                  update_id,
                                  signup_id,
                                  rs_update);
        }
        else
        {
            UMS_LOG_ERROR(("Failed to get signup id"));
        }
    }

    if (cat_cbs->free_list_cb != NULL)
    {
        if (cat_cbs->free_list_cb(list) != UMS_CAT_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to free list"));
        }
    }

    startUpdateTimer();
}

/** Add a RecordTask and RecordSchedule entries to the LastChange
 * document for each booking.
 *
 * RecordSchedules will only be added for bookings that are not part
 * of a series.
 *
 * @param[in] update_id - Update ID associated with this change.
 *
 * @param[in] list - list of booking which have changes.
 *
 * @param[in] n_bookings - Number of bookings in the list.
 *
 * @param[in] rs_update - Function to format changed RecordSchedules.
 *
 * @param[in] rt_update - Function to format changed RecordTasks.
 */
static void UpdateBookings(enum update_type update_type,
                           uint32_t update_id,
                           UMS_CAT_LIST_HANDLE list,
                           uint32_t n_bookings)
{
    uint32_t idx;
    uint32_t booking_id;
    uint32_t signup_id;
    uint32_t rs_id = 0u;
    enum UMS_CAT_BookingType booking_type;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    last_change_mod_fn rs_update = NULL;
    last_change_mod_fn rt_update = NULL;
    UMS_DECLARE_FN();

    for (idx = 0u; idx < n_bookings; idx++)
    {
        if (cat_cbs->get_booking_id_cb(list, idx, &booking_id) != UMS_CAT_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to get booking id"));
        }
        else if (cat_cbs->get_booking_type_cb(list, idx, &booking_type) != UMS_CAT_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to get booking type"));
        }
        else
        {
            /* The elements we add to the LastChange document depend on whether
             * the booking is part of a signup as follows.
             *
             * Booking part of series
             * ----------------------
             * Insert booking  RS mod     RT add
             * Delete booking  RS mod     RT del
             * Modify booking             RT mod
             *
             * Adding or deleting bookings means that the currentRecordTaskCount
             * for the RS is changed so we have a RS mod. If the booking is
             * modified we don't know if any corresponding properties of the RS
             * are modified so we don't add an RS entry.
             *
             * Bookings not part of a series
             * -----------------------------
             * Insert booking  RS add     RT add
             * Delete booking  RS del     RT del
             * Modify booking  RS mod     RT mod
             *
             * There's a one to one relationship between RS and RT, hence the above.
             */

            rs_update = NULL;
            rt_update = NULL;

            if (booking_type == UMS_CAT_BT_PART_OF_SIGNUP)
            {
                if (cat_cbs->get_signup_id_cb(list, idx, &signup_id) != UMS_CAT_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Failed to get signup id"));
                }
                else
                {
                    rs_id = signup_id;

                    if (update_type == INSERT_BOOKINGS)
                    {
                        rs_update = UMS_SRSS_LC_RSMod;
                        rt_update = UMS_SRSS_LC_RTAdd;
                    }
                    else if (update_type == DELETE_BOOKINGS)
                    {
                        rs_update = UMS_SRSS_LC_RSMod;
                        rt_update = UMS_SRSS_LC_RTDel;
                    }
                    else /* MODIFY_BOOKINGS */
                    {
                        rs_update = NULL;
                        rt_update = UMS_SRSS_LC_RTMod;
                    }
                }
            }
            else if (booking_type == UMS_CAT_BT_SINGLE_BOOKING)
            {
                rs_id = booking_id;

                if (update_type == INSERT_BOOKINGS)
                {
                    rs_update = UMS_SRSS_LC_RSMod;
                    rt_update = UMS_SRSS_LC_RTAdd;
                }
                else if (update_type == DELETE_BOOKINGS)
                {
                    rs_update = UMS_SRSS_LC_RSDel;
                    rt_update = UMS_SRSS_LC_RTDel;
                }
                else /* MODIFY_BOOKINGS */
                {
                    rs_update = NULL;
                    rt_update = UMS_SRSS_LC_RTMod;
                }
            }
            else if ((booking_type == UMS_CAT_BT_UNDEF) &&
                     (update_type == DELETE_BOOKINGS))
            {
                /* This is a special case. When constructing the list of
                 * deleted bookings the UMS client may no longer have
                 * information about the type of booking. Therefore we only
                 * add the RecordTaskDeleted entries. The SRS client should
                 * have cached information about the bookings / signups and
                 * so can work out if necessary, if the booking was part of a
                 * signup or not.
                 */
                rs_update = NULL;
                rt_update = UMS_SRSS_LC_RTDel;
            }
            else
            {
                UMS_LOG_ERROR(("Unknown booking type %d", booking_type));
            }

            if (rs_update != NULL)
            {
                UpdateLastChangeDocRS(booking_type,
                                      update_id,
                                      rs_id,
                                      rs_update);
            }

            if (rt_update != NULL)
            {
                UpdateLastChangeDocRT(update_id,
                                      booking_id,
                                      rt_update);
            }
        }
    }

    if (cat_cbs->free_list_cb != NULL)
    {
        if (cat_cbs->free_list_cb(list) != UMS_CAT_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to free list"));
        }
    }

    /* only start timer if we've performed an update */
    if ((rs_update != NULL) || (rt_update != NULL))
    {
        startUpdateTimer();
    }
}


/** Called by CAT interface notification functions when there has been a change
 *  to the catalogue. Posts an event to the SRS thread so that update processing
 *  is handled in the context of SRS.
 *
 * @param[in] update_type - type of update to the catalogue.
 * @param[in] list - list of updated catalogue entries.
 * @param[in] num_in_list - number of entries in list.
 */
static void NotifyCatalogueUpdated(enum update_type update_type,
                                   UMS_CAT_LIST_HANDLE list,
                                   uint32_t num_in_list)
{
    struct update_details payload;
    UMS_DECLARE_FN();

    UMS_SRSS_ST_IncrementUpdateID(&payload.update_id);

    payload.update_type = update_type;
    payload.list = list;
    payload.num_in_list = num_in_list;

    if (UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_CATALOGUE_UPDATED,
                          &payload, sizeof(payload)) != UMS_STATUS_OK)
    {
        const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();

        UMS_LOG_ERROR(("Failed to post catalogue update to SRSS thread"));

        if (cat_cbs->free_list_cb != NULL)
        {
            if (cat_cbs->free_list_cb(list) != UMS_CAT_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to free list"));
            }
        }
    }
}

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_SRSS_ST_Init(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if (f_srss_st_init == false)
    {
        ret_status = UMS_SRSS_LC_Create(&f_last_change_doc);

        if (ret_status == UMS_STATUS_OK)
        {
            /* Reset the update ID on every re-initialisation */
            f_state_update_id = 0u;

            f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
            f_srss_st_init = true;
        }
        else
        {
            UMS_LOG_ERROR(("Failed to initialise"));
        }
    }

    return ret_status;
}


SYSTEM_STATUS UMS_SRSS_ST_Term(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if (f_srss_st_init == true)
    {
        if (f_updateAlarmHdl != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            if (!SYSTEM_STATUS_IS_OK(SYSTEMALARM_Cancel(f_updateAlarmHdl)))
            {
                /* We shouldn't fail the runlevel shutdown because we failed to
                 * clear the alarm */
                UMS_LOG_ERROR(("Failed to cancel alarm"));
            }
            f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }

        SYSTEMUTIL_XML_Document_free(f_last_change_doc);
        f_last_change_doc = NULL;

        f_srss_st_init = false;
    }

    return ret_status;
}


SYSTEM_STATUS UMS_SRSS_ST_Start(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;

    sendLastChangeDoc();

    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_ST_Stop(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;

    return ret_status;
}

void UMS_SRSS_ST_IncrementUpdateID(uint32_t *update_id)
{
    *update_id = ++f_state_update_id;
}

uint32_t UMS_SRSS_ST_GetUpdateID(void)
{
    return f_state_update_id;
}

void UMS_SRSS_InsertSignups(UMS_CAT_LIST_HANDLE list, uint32_t n_signups)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Insert Signups : %d signups", n_signups));

    NotifyCatalogueUpdated(INSERT_SIGNUPS, list, n_signups);
}

void UMS_SRSS_InsertBookings(UMS_CAT_LIST_HANDLE list, uint32_t n_bookings)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Insert Bookings: %d bookings", n_bookings));

    NotifyCatalogueUpdated(INSERT_BOOKINGS, list, n_bookings);
}

void UMS_SRSS_ModifySignups(UMS_CAT_LIST_HANDLE list, uint32_t n_signups)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Modify Signups : %d signups", n_signups));

    NotifyCatalogueUpdated(MODIFY_SIGNUPS, list, n_signups);
}

void UMS_SRSS_ModifyBookings(UMS_CAT_LIST_HANDLE list, uint32_t n_bookings)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Modify Bookings: %d bookings", n_bookings));

    NotifyCatalogueUpdated(MODIFY_BOOKINGS, list, n_bookings);
}

void UMS_SRSS_DeleteSignups(UMS_CAT_LIST_HANDLE list, uint32_t n_signups)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Delete Signups : %d signups", n_signups));

    NotifyCatalogueUpdated(DELETE_SIGNUPS, list, n_signups);
}

void UMS_SRSS_DeleteBookings(UMS_CAT_LIST_HANDLE list, uint32_t n_bookings)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Delete Bookings: %d bookings", n_bookings));

    NotifyCatalogueUpdated(DELETE_BOOKINGS, list, n_bookings);
}

void UMS_SRSS_CatalogueUpdateHandler(const void *payload)
{
    const struct update_details *update_details = payload;
    UMS_DECLARE_FN();

    switch (update_details->update_type)
    {
        case INSERT_BOOKINGS:
        case MODIFY_BOOKINGS:
        case DELETE_BOOKINGS:
            UpdateBookings(update_details->update_type, update_details->update_id,
                           update_details->list, update_details->num_in_list);
            break;

        case INSERT_SIGNUPS:
        case MODIFY_SIGNUPS:
        case DELETE_SIGNUPS:
            UpdateSignups(update_details->update_type, update_details->update_id,
                          update_details->list, update_details->num_in_list);
            break;

        default:
        {
            const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();

            UMS_LOG_ERROR(("Unknown catalogue update type %d", update_details->update_type));

            if (cat_cbs->free_list_cb != NULL)
            {
                if (cat_cbs->free_list_cb(update_details->list) != UMS_CAT_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Failed to free list"));
                }
            }
            break;
        }
    }
}

void UMS_SRSS_SendLastChangeDoc(const void *payload)
{
    UMS_DECLARE_FN();
    UNUSED(payload);

    /* Reset the alarm handle */
    f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;

    sendLastChangeDoc();
}

