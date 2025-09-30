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
 *
 * File :        mock_bm.c
 * Description : This file contains a mock implementation of a UMS client's
 *               Booking Manager.
 *
 */

#include <stdlib.h>
#include <semaphore.h>

#include "CUnit.h"

#include "systemlocator.h"
#include "systemutil_thread.h"

#include "ixml.h"
#include "compare_utils.h"
#include "convert_utils.h"
#include "th_thread.h"
#include "xml_utils.h"
#include "list.h"
#include "ums_bm.h"

#include "ums_test.h"

#include "mock_bm.h"

/* Type of booking request */
enum booking_request_type
{
    BOOK_BY_PROG_CODE,
    BOOK_BY_SCHED,
    BOOK_BY_TIME,
    BOOK_SERIES,
    BOOK_REVIEW_BUFFER,
    REMOVE_BOOKING,
    UNSUBSCRIBE_SERIES,
    STOP_AND_SAVE,
    RESUME_RECORDING,
    UNLINK_BOOKING,
    GET_RT_CONFLICTS,
    GET_SESSION_HDL,
    TEST_CONFLICT_RES,
    COMMIT_CONFLICT_RES,
    IGNORE_CONFLICT
};

/* After receiving booking request, callback into UMS is done in separate thread.
 * This contains the data posted to that thread. */
struct bm_callback_data
{
    enum booking_request_type booking_req_type;
    IXML_Document *booking_req;
    void *priv;
};

/* Contains values that we expect to get in BM request and values to be set
 * in callback to UMS. */
struct exp_bm_req
{
    /* Common values */
    const char *test_suite;
    char test_name[50];
    IXML_Document *args;  /* BM call args to be compared with expected result. */
    uint32_t upnp_error_code; /* Result of the BM action */

    /* following are used for CreateRecordSchedule only */
    uint32_t booking_id;
    uint32_t signup_id;

    /* following are used for conflicts only */
    uint32_t num_bookings;      /* [X_NDS_]GetRecordTaskConflicts */
    uint32_t *bookings_list;    /* [X_NDS_]GetRecordTaskConflicts */
    SYSTEM_STATUS op_status;    /* X_NDS_TestConflictResolution */
    uint32_t sess_hdl;          /* X_NDS_GetBookingConflictSessionHandle */
};

/* Callback return statuses. Can be set by tests to simulate failures etc. */
static struct bm_cbs_ret_status f_cbs_ret_status;

/* List of callbacks to be invoked by BM test thread */
static struct list_head f_bm_cb_list;

/* Mutex used to protect callback list */
static SYSTEMUTIL_THR_Mutex_t f_bm_cb_list_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* Semaphore used to wake thread */
static sem_t f_bm_cb_sem;

/* BM callback thread handle */
static int f_bm_cb_thread = -1;

/* Expected booking request arguments from UMS */
static struct exp_bm_req f_exp_bm_req;

/* Returns the equivalent string for the locator in malloc'd memory so must be
   freed after use. */
static char* get_locator_string(SYSTEMLOCATOR_Handle handle)
{
    char *loc_str = NULL;
    uint32_t size;
    SYSTEM_STATUS status;

    if (handle != SYSTEMLOCATOR_NULL_HANDLE)
    {
        status = SYSTEMLOCATOR_GetSize(handle, &size);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            loc_str = malloc((size_t)size);

            if (loc_str != NULL)
            {
                status = SYSTEMLOCATOR_GetURI(handle, size, (uint8_t *)loc_str);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    DBG(("Failed to get external representation of locator\n"));
                    (void)free(loc_str);
                    loc_str = NULL;
                }
            }
            else
            {
                DBG(("Failed to allocate memory for locator string\n"));
            }
        }
        else
        {
            DBG(("Failed to get size of locator\n"));
        }
    }

    return loc_str;
}

/* Returns the booking type as a string */
static const char *get_booking_type_str(enum UMS_BM_BookingType booking_type)
{
    char *str;

    if (booking_type == UMS_BM_BOOKING_TYPE_RECORD)
    {
        str = "RECORD";
    }
    else if (booking_type == UMS_BM_BOOKING_TYPE_REMIND)
    {
        str = "REMIND";
    }
    else
    {
        DBG(("Unrecognised booking type %d", booking_type));
        str = "INVALID";
    }

    return str;
}

/* Adds an element for a uint32_t value */
static bool add_uint_ele(const char *ele_name,
                         uint32_t value,
                         bool add_in_hex,
                         IXML_Node *node)
{
    char value_str[STR_FORMATTED_UINT_STORAGE];

    if (add_in_hex == false)
    {
        snprintf(value_str, sizeof(value_str),"%u", value);
    }
    else
    {
        snprintf(value_str, sizeof(value_str),"%x", value);
    }

    return TH_XML_AppendChildElementAndTextNode(node, ele_name, value_str);
}

/* Adds an element for a SYSTEMTIME_TIMEDATE value */
static bool add_time_ele(const char *ele_name,
                         SYSTEMTIME_TIMEDATE value,
                         IXML_Node *node)
{
    char time_buff[STR_FORMATTED_DATE_TIME_STORAGE];

    UMSTest_formatUtcTime(value, time_buff, sizeof(time_buff));

    return TH_XML_AppendChildElementAndTextNode(node,
                                                ele_name,
                                                time_buff);
}

/* Adds elements for optional activePeriod and totalDesiredRecordTasks properties */
static bool add_recording_limits(const struct UMS_BM_RecLimits *recording_limits,
                                 IXML_Node *node)
{
    bool result = true;

    /* totalDesiredRecordTasks is optional */
    if (recording_limits->max_num_recordings != 0)
    {
        result = add_uint_ele("MaxNumRecordings",
                              recording_limits->max_num_recordings,
                              false,
                              node);
    }

    /* activePeriod is optional */
    if ((result == true) &&
        ((recording_limits->active_period_start != 0u) ||
         (recording_limits->active_period_end != 0u)))
    {
        if (recording_limits->active_period_start == 0u)
        {
            result = TH_XML_AppendChildElementAndTextNode(node,
                                                          "ActivePeriodStart",
                                                          "NOW");
        }
        else
        {
            result = add_time_ele("ActivePeriodStart",
                                  recording_limits->active_period_start,
                                  node);
        }

        if (result == true)
        {
            if (recording_limits->active_period_end == 0u)
            {
                result = TH_XML_AppendChildElementAndTextNode(node,
                                                              "ActivePeriodEnd",
                                                              "INFINITY");
            }
            else
            {
                result = add_time_ele("ActivePeriodEnd",
                                      recording_limits->active_period_end,
                                      node);
            }
        }
    }

    return result;
}

/* Posts a message to the callback thread which then calls into UMS to provide
 * the booking action result.
 *
 * req_type specifies the type of booking being made.
 * bm_req contains all the booking arguments passed by UMS so that they can be
 * compared with expected values.
 * priv is the private data passed in the booking request and that must be
 * passed back to UMS in the booking response call.
 */
static SYSTEM_STATUS post_bm_callback(enum booking_request_type req_type,
                                      IXML_Document *bm_req,
                                      void *priv)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;

    struct bm_callback_data *cb_data;

    cb_data = malloc(sizeof(*cb_data));

    if (cb_data != NULL)
    {
        cb_data->booking_req_type = req_type;
        cb_data->booking_req = bm_req;
        cb_data->priv = priv;

        (void) SYSTEMUTIL_THR_MutexLock(&f_bm_cb_list_mutex);
        list_add_tail(&f_bm_cb_list, cb_data);
        (void) SYSTEMUTIL_THR_MutexUnlock(&f_bm_cb_list_mutex);
        (void)sem_post(&f_bm_cb_sem);

        ret_status = UMS_BM_STATUS_OK;
    }
    else
    {
        DBG(("Failed to allocate memory for callback data\n"));
    }

    return ret_status;
}

static SYSTEM_STATUS post_bm_action(uint32_t id,
                                    SYSTEM_STATUS default_ret_status,
                                    const char *request_type_str,
                                    const char *id_type_str,
                                    enum booking_request_type booking_request_type,
                                    void *priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = default_ret_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "BookingRequest");

            if (booking_ele != NULL)
            {
                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "RequestType",
                                                          request_type_str) == true)
                {
                    if (add_uint_ele(id_type_str,
                                     id,
                                     true,
                                     (IXML_Node *)booking_ele) == true)
                    {
                        ret_status = post_bm_callback(booking_request_type, doc, priv);
                    }
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("% action failed\n", request_type_str));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;

}

/**********************************************************************
 *  The following functions are mock implementations of Booking Manager
 *  functions. See ums_bm.h for a full description of their prototypes.
 **********************************************************************/

static SYSTEM_STATUS bm_start_session(void)
{
    return f_cbs_ret_status.start_session_status;
}

static SYSTEM_STATUS bm_stop_session(void)
{
    return f_cbs_ret_status.stop_session_status;
}

static SYSTEM_STATUS bm_book_by_sched(const struct UMS_BM_BookSchedParams *booking_params,
                                      void *priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.book_by_sched_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "BookingRequest");

            if (booking_ele != NULL)
            {
                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "RequestType",
                                                          "BookBySched") == true)
                {
                    const char *conf_res = booking_params->conflict_res_supported ? "true" : "false";

                    if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                             "ConflictRes",
                                                             conf_res)
                                                             == true)
                    {
                        char *loc_str = get_locator_string(booking_params->prog_loc);

                        if (loc_str != NULL)
                        {
                            if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                                     "ProgLocator",
                                                                     loc_str)
                                                                     == true)
                            {
                                const char *booking_type_str = get_booking_type_str(booking_params->booking_type);

                                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                                         "BookingType",
                                                                         booking_type_str)
                                                                         == true)
                                {
                                    if ((NULL == booking_params->desired_rec_quality) ||
                                        (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                                         "DesiredRecordQuality",
                                                                         (const char *)booking_params->desired_rec_quality)
                                                                         == true))
                                    {
                                        ret_status = post_bm_callback(BOOK_BY_SCHED, doc, priv);
                                    }
                                }
                            }
                            free(loc_str);
                        }
                    }
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_book_by_sched failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS bm_book_by_program_code(const struct UMS_BM_BookProgCodeParams *booking_params,
                                             void *priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.book_by_sched_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "BookingRequest");

            if (booking_ele != NULL)
            {
                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "RequestType",
                                                          "BookByProgCode") == true)
                {
                    const char *conf_res = booking_params->conflict_res_supported ? "true" : "false";

                    if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                             "ConflictRes",
                                                             conf_res)
                                                             == true)
                    {
                        if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                                 "ProgCodeLocator",
                                                                 (const char *)booking_params->prog_code)
                                                                 == true)
                        {
                            if ((NULL == booking_params->desired_rec_quality) ||
                                (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                                 "DesiredRecordQuality",
                                                                 (const char *)booking_params->desired_rec_quality)
                                                                 == true))
                            {
                                ret_status = post_bm_callback(BOOK_BY_PROG_CODE, doc, priv);
                            }
                        }
                    }
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_book_by_program_code failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS bm_book_by_time(const struct UMS_BM_BookTimeParams *booking_params,
                                     void *priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.book_by_time_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "BookingRequest");

            if (booking_ele != NULL)
            {
                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "RequestType",
                                                          "BookByTime") == true)
                {
                    const char *conf_res = booking_params->conflict_res_supported ? "true" : "false";

                    if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                             "ConflictRes",
                                                             conf_res)
                                                             == true)
                    {
                        char *loc_str = get_locator_string(booking_params->ch_loc);

                        if (loc_str != NULL)
                        {
                            if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                                     "ChanLocator",
                                                                     loc_str)
                                                                     == true)
                            {
                                ret_status = UMS_BM_STATUS_OK;
                            }
                            free(loc_str);
                        }
                    }
                }
            }

            if (ret_status == UMS_BM_STATUS_OK)
            {
                char time_buff[STR_FORMATTED_DATE_TIME_STORAGE];
                char *time_str = time_buff;
                UMSTest_formatUtcTime(booking_params->mdate->time, time_buff, sizeof(time_buff));

                if ((booking_params->mdate->freq == UMS_BM_FREQ_DAILY) ||
                     (booking_params->mdate->freq == UMS_BM_FREQ_WEEKLY))
                {
                    /* strip off date */
                    time_str = strchr(time_buff, 'T');
                }

                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "Time",
                                                          time_str) == false)
                {
                    ret_status = UMS_BM_STATUS_FAILED;
                }
            }

            if (ret_status == UMS_BM_STATUS_OK)
            {
                char day_str[4];

                snprintf(day_str, sizeof(day_str),"%u", booking_params->mdate->days);

                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "Day",
                                                          day_str) == false)
                {
                    ret_status = UMS_BM_STATUS_FAILED;
                }
            }

            if (ret_status == UMS_BM_STATUS_OK)
            {
                if ((booking_params->mdate->freq > UMS_BM_FREQ_UNDEF) &&
                     (booking_params->mdate->freq < UMS_BM_FREQ_LASTVALUE))
                {
                    char freq_str[4];

                    snprintf(freq_str, sizeof(freq_str),"%d", booking_params->mdate->freq);

                    if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                              "Freq",
                                                              freq_str) == false)
                    {
                        ret_status = UMS_BM_STATUS_FAILED;
                    }
                }
            }

            if (ret_status == UMS_BM_STATUS_OK)
            {
                if (add_uint_ele("Duration",
                                 booking_params->duration,
                                 false,
                                 (IXML_Node *)booking_ele) == false)
                {
                    ret_status = UMS_BM_STATUS_FAILED;
                }
            }

            if (ret_status == UMS_BM_STATUS_OK)
            {
                if (add_recording_limits(booking_params->recording_limits,
                                         (IXML_Node *)booking_ele) == false)
                {
                        ret_status = UMS_BM_STATUS_FAILED;
                }
            }

            if (ret_status == UMS_BM_STATUS_OK)
            {
                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "Title",
                                                          (char *)booking_params->title) == false)
                {
                    ret_status = UMS_BM_STATUS_FAILED;
                }
            }

            if (ret_status == UMS_BM_STATUS_OK)
            {
                const char *booking_type_str = get_booking_type_str(booking_params->booking_type);

                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "BookingType",
                                                          booking_type_str) == false)
                {
                    ret_status = UMS_BM_STATUS_FAILED;
                }
            }


            if (ret_status == UMS_BM_STATUS_OK)
            {
                if ((NULL != booking_params->desired_rec_quality) &&
                    (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                     "DesiredRecordQuality",
                                                     (const char *)booking_params->desired_rec_quality)
                                                     == false))
                {
                    ret_status = UMS_BM_STATUS_FAILED;
                }
            }

            if (ret_status == UMS_BM_STATUS_OK)
            {

                ret_status = post_bm_callback(BOOK_BY_TIME, doc, priv);
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_book_by_time failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS bm_book_series(const struct UMS_BM_BookSeriesParams *booking_params,
                                    void *priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.book_series_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "BookingRequest");

            if (booking_ele != NULL)
            {
                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "RequestType",
                                                          "BookSeries") == true)
                {
                    const char *conf_res = booking_params->conflict_res_supported ? "true" : "false";

                    if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                             "ConflictRes",
                                                             conf_res)
                                                             == true)
                    {
                        if (add_uint_ele("SeriesId",
                                          booking_params->series_id,
                                          false,
                                         (IXML_Node *)booking_ele) == true)
                        {
                            if (add_uint_ele("BookingId",
                                             booking_params->booking_id,
                                             false,
                                             (IXML_Node *)booking_ele) == true)
                            {
                                if (add_recording_limits(booking_params->recording_limits,
                                                         (IXML_Node *)booking_ele) == true)
                                {
                                    if ((NULL == booking_params->desired_rec_quality) ||
                                        (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                                         "DesiredRecordQuality",
                                                                         (const char *)booking_params->desired_rec_quality)
                                                                         == true))
                                    {
                                        ret_status = post_bm_callback(BOOK_SERIES, doc, priv);
                                    }
                                }
                                else
                                {
                                    ret_status = UMS_BM_STATUS_FAILED;
                                }
                            }
                        }
                    }
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_book_series failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS bm_book_review_buffer(const struct UMS_BM_BookReviewBuffParams *booking_params,
                                           void *priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.book_review_buffer_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "BookingRequest");

            if (booking_ele != NULL)
            {
                if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                          "RequestType",
                                                          "BookReviewBuffer") == true)
                {
                    const char *conf_res = booking_params->conflict_res_supported ? "true" : "false";

                    if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                             "ConflictRes",
                                                             conf_res)
                                                             == true)
                    {
                        char *loc_str = get_locator_string(booking_params->rb_loc);

                        if (loc_str != NULL)
                        {
                            if (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                                     "ReviewBuffLocator",
                                                                     loc_str)
                                                                     == true)
                            {
                                if ((NULL == booking_params->desired_rec_quality) ||
                                    (TH_XML_AppendChildElementAndTextNode((IXML_Node *)booking_ele,
                                                                     "DesiredRecordQuality",
                                                                     (const char *)booking_params->desired_rec_quality)
                                                                     == true))
                                {
                                    ret_status = post_bm_callback(BOOK_REVIEW_BUFFER, doc, priv);
                                }
                            }
                            free(loc_str);
                        }
                    }
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_book_review_buffer failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS bm_remove_booking(uint32_t booking_id,
                                       void *priv)
{
    return post_bm_action(booking_id,
                          f_cbs_ret_status.remove_booking_status,
                          "RemoveBooking",
                          "BookingId",
                          REMOVE_BOOKING,
                          priv);
}

static SYSTEM_STATUS bm_unsubscribe_series(uint32_t signup_id,
                                           void *priv)
{
    return post_bm_action(signup_id,
                          f_cbs_ret_status.unsubscribe_series_status,
                          "UnsubscribeSeries",
                          "SignupId",
                          UNSUBSCRIBE_SERIES,
                          priv);
}

static SYSTEM_STATUS bm_stop_and_save(uint32_t booking_id,
                                      void *priv)
{
    return post_bm_action(booking_id,
                          f_cbs_ret_status.stop_and_save_status,
                          "StopAndSave",
                          "BookingId",
                          STOP_AND_SAVE,
                          priv);
}

static SYSTEM_STATUS bm_resume_recording(uint32_t booking_id,
                                         void *priv)
{
    return post_bm_action(booking_id,
                          f_cbs_ret_status.resume_recording_status,
                          "ResumeRecording",
                          "BookingId",
                          RESUME_RECORDING,
                          priv);
}

static SYSTEM_STATUS bm_unlink_booking(uint32_t booking_id,
                                       void *priv)
{
    return post_bm_action(booking_id,
                          f_cbs_ret_status.unlink_booking_status,
                          "UnlinkBooking",
                          "BookingId",
                          UNLINK_BOOKING,
                          priv);
}

/* Test harness implementation of UMS_BM_GetConflicts callback */
static SYSTEM_STATUS bm_get_conflicts(uint32_t booking_id,
                                      enum UMS_BM_CNF_QUERY_TYPE query_type,
                                      void *ums_priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_conflicts_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "GetRTConflicts");

            if (booking_ele != NULL)
            {
                if (add_uint_ele("BookingId",
                                 booking_id,
                                 true,
                                 (IXML_Node *)booking_ele) == true)
                {
                    if (add_uint_ele("QueryType",
                                     query_type,
                                     false,
                                     (IXML_Node *)booking_ele) == true)
                    {
                        ret_status = post_bm_callback(GET_RT_CONFLICTS,
                                                      doc,
                                                      ums_priv);
                    }
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_get_conflicts failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

/* Test harness implementation of UMS_BM_GetConflictSessionHandle */
static SYSTEM_STATUS bm_get_sess_hdl(uint32_t sign_up_id,
                                     uint32_t booking_id,
                                     void *ums_priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_conflict_sess_hdl;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "GetConflictSessHdl");

            if (booking_ele != NULL)
            {
                if (add_uint_ele("SignupId",
                                 sign_up_id,
                                 true,
                                 (IXML_Node *)booking_ele) == true)
                {
                    if (add_uint_ele("BookingId",
                                     booking_id,
                                     true,
                                     (IXML_Node *)booking_ele) == true)
                    {
                        ret_status = post_bm_callback(GET_SESSION_HDL,
                                                      doc,
                                                      ums_priv);
                    }
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_test_get_sess_hdl failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

/* Test harness implementation of UMS_BM_TestConflictRes */
static SYSTEM_STATUS bm_test_conflict_res(uint32_t cnf_session_hdl,
                                          const uint32_t *booking_ids,
                                          uint32_t num_booking_ids,
                                          void *ums_priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.test_conflict_res_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "TestConflictRes");

            if (booking_ele != NULL)
            {
                if (add_uint_ele("SessionHandle",
                                 cnf_session_hdl,
                                 false,
                                 (IXML_Node *)booking_ele) == true)
                {
                    uint32_t idx;

                    for (idx = 0u; idx < num_booking_ids; idx++)
                    {
                        if (add_uint_ele("BookingId",
                                         booking_ids[idx],
                                         true,
                                         (IXML_Node *)booking_ele) == false)
                        {
                            break;
                        }
                    }

                    if (idx == num_booking_ids)
                    {
                        ret_status = post_bm_callback(TEST_CONFLICT_RES,
                                                      doc,
                                                      ums_priv);
                    }
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_test_conflict_res failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

/* Test harness implementation of UMS_BM_CommitConflictRes */
static SYSTEM_STATUS bm_commit_conflict_res(uint32_t cnf_session_hdl,
                                            const uint32_t *booking_ids,
                                            uint32_t num_booking_ids,
                                            bool auto_resolve,
                                            bool must_resolve,
                                            void *ums_priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.commit_conflict_res_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "CommitConflictRes");

            if (booking_ele != NULL)
            {
                if (add_uint_ele("SessionHandle",
                                 cnf_session_hdl,
                                 false,
                                 (IXML_Node *)booking_ele) == true)
                {
                    uint32_t idx;

                    for (idx = 0u; idx < num_booking_ids; idx++)
                    {
                        if (add_uint_ele("BookingId",
                                         booking_ids[idx],
                                         true,
                                         (IXML_Node *)booking_ele) == false)
                        {
                            break;
                        }
                    }

                    if (idx == num_booking_ids)
                    {
                        if (add_uint_ele("AutoResolve",
                                         auto_resolve,
                                         false,
                                         (IXML_Node *)booking_ele) == true)
                        {
                            if (add_uint_ele("MustResolve",
                                             must_resolve,
                                             false,
                                             (IXML_Node *)booking_ele) == true)
                            {
                                ret_status = post_bm_callback(COMMIT_CONFLICT_RES,
                                                              doc,
                                                              ums_priv);
                            }
                        }
                    }
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_test_conflict_res failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

/* Test harness implementation of UMS_BM_IgnoreConflict */
static SYSTEM_STATUS bm_ignore_conflict(uint32_t cnf_session_hdl, void *ums_priv)
{
    IXML_Element *booking_ele;
    IXML_Document *doc;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.commit_conflict_res_status;

    if (ret_status == UMS_BM_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            booking_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc, "IgnoreConflict");

            if (booking_ele != NULL)
            {
                if (add_uint_ele("SessionHandle",
                                 cnf_session_hdl,
                                 false,
                                 (IXML_Node *)booking_ele) == true)
                {
                    ret_status = post_bm_callback(IGNORE_CONFLICT,
                                                  doc,
                                                  ums_priv);
                }
            }

            if (ret_status != UMS_BM_STATUS_OK)
            {
                DBG(("bm_ignore_conflict failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

/* This function is run in a separate thread and handles the booking response
 * callbacks to UMS. */
static void *bm_cb_thread(void *arg)
{
    bool running = true;

    NON_CONST(arg);

    DBG(("BM mock callback thread starting\n"));

    while (running)
    {
        struct bm_callback_data *cb_data;

        /* Wait for a callback request */
        (void)sem_wait(&f_bm_cb_sem);

        (void) SYSTEMUTIL_THR_MutexLock(&f_bm_cb_list_mutex);
        cb_data = list_pop_head(&f_bm_cb_list);
        (void) SYSTEMUTIL_THR_MutexUnlock(&f_bm_cb_list_mutex);

        if (cb_data == NULL) /* called from mock_bm_term */
        {
            running = false; /* exit running loop and end the thread */
        }
        else
        {
            /* check we've got the expected booking request arguments from UMS */
            if (compareNodes_debug(f_exp_bm_req.test_suite,
                                   f_exp_bm_req.test_name,
                                   (IXML_Node *)cb_data->booking_req,
                                   (IXML_Node *)f_exp_bm_req.args) != 0)
            {
                CU_FAIL("compareNodes(result_node, expected) != 0");
                DBG(("compareNodes(result_node, expected) != 0"
                     "for BM request in test %s\\%s\n",
                     f_exp_bm_req.test_suite, f_exp_bm_req.test_name));
            }

            ixmlDocument_free(cb_data->booking_req);
            ixmlDocument_free(f_exp_bm_req.args);

            /* Now call into UMS to give it the result of the booking action */
            switch (cb_data->booking_req_type)
            {
                case BOOK_BY_PROG_CODE:
                case BOOK_BY_SCHED:
                case BOOK_BY_TIME:
                case BOOK_REVIEW_BUFFER:
                    UMS_BM_BookingComplete(f_exp_bm_req.upnp_error_code,
                                           cb_data->priv,
                                           f_exp_bm_req.booking_id);
                    break;

                case BOOK_SERIES:
                    UMS_BM_SeriesLinkComplete(f_exp_bm_req.upnp_error_code,
                                              cb_data->priv,
                                              f_exp_bm_req.signup_id);
                    break;

                case REMOVE_BOOKING:
                case UNSUBSCRIBE_SERIES:
                case STOP_AND_SAVE:
                case RESUME_RECORDING:
                case UNLINK_BOOKING:
                    UMS_BM_ActionComplete(f_exp_bm_req.upnp_error_code,
                                          cb_data->priv);
                    break;

                case GET_RT_CONFLICTS:
                    UMS_BM_GetConflictsResponse(f_exp_bm_req.upnp_error_code,
                                                f_exp_bm_req.num_bookings,
                                                f_exp_bm_req.bookings_list,
                                                cb_data->priv);
                    break;

                case GET_SESSION_HDL:
                    UMS_BM_GetSessionHdlResponse(f_exp_bm_req.upnp_error_code,
                                                 f_exp_bm_req.sess_hdl,
                                                 cb_data->priv);
                    break;

                case TEST_CONFLICT_RES:
                    UMS_BM_TestConflictResResponse(f_exp_bm_req.op_status,
                                                   f_exp_bm_req.upnp_error_code,
                                                   cb_data->priv);
                    break;

                case COMMIT_CONFLICT_RES:
                    UMS_BM_CommitConflictResResponse(f_exp_bm_req.op_status,
                                                     f_exp_bm_req.upnp_error_code,
                                                     cb_data->priv);
                    break;

                case IGNORE_CONFLICT:
                    UMS_BM_IgnoreConflictResponse(f_exp_bm_req.upnp_error_code,
                                                  cb_data->priv);
                    break;

                default:
                    DBG(("Unrecognised booking type %d\n", cb_data->booking_req_type));
                    break;
            }

            free(cb_data);
        }
    }

    DBG(("BM mock callback thread stopping\n"));

    return NULL;
}


/*********************************************************
 * The following are functions called by the test suites.
 *********************************************************/

/* Initialise the Booking Manager mock */
int mock_bm_init(bool support_book_by_sched,
                 bool support_book_by_time,
                 bool support_book_review_buffer,
                 bool support_book_by_prog,
                 bool support_book_series)
{
    int err = 1;

    if (UMS_BM_Init() == UMS_BM_STATUS_OK)
    {
        struct UMS_BM_Callbacks bm_cbs;

        bm_cbs.start_session_cb = bm_start_session;
        bm_cbs.stop_session_cb = bm_stop_session;
        if (support_book_by_sched == true)
        {
            bm_cbs.book_by_sched_cb = bm_book_by_sched;
        }
        else
        {
            bm_cbs.book_by_sched_cb = NULL;
        }
        if (support_book_by_time == true)
        {
            bm_cbs.book_by_time_cb = bm_book_by_time;
        }
        else
        {
            bm_cbs.book_by_time_cb = NULL;
        }
        if (support_book_review_buffer == true)
        {
            bm_cbs.book_review_buffer_cb = bm_book_review_buffer;
        }
        else
        {
            bm_cbs.book_review_buffer_cb = NULL;
        }
        if (support_book_by_prog == true)
        {
            bm_cbs.book_by_prog_code_cb = bm_book_by_program_code;
        }
        else
        {
            bm_cbs.book_by_prog_code_cb = NULL;
        }
        if (support_book_series == true)
        {
            bm_cbs.book_series_cb = bm_book_series;
        }
        else
        {
            bm_cbs.book_series_cb = NULL;
        }

        bm_cbs.remove_booking_cb = bm_remove_booking;
        bm_cbs.unsubscribe_series_cb = bm_unsubscribe_series;
        bm_cbs.stop_and_save_cb = bm_stop_and_save;
        bm_cbs.resume_recording_cb = bm_resume_recording;
        bm_cbs.unlink_booking_cb = bm_unlink_booking;
        bm_cbs.get_conflicts_cb = bm_get_conflicts;
        bm_cbs.get_conflict_session_hdl_cb = bm_get_sess_hdl;
        bm_cbs.test_conflict_res_cb = bm_test_conflict_res;
        bm_cbs.commit_conflict_res_cb = bm_commit_conflict_res;
        bm_cbs.ignore_conflicts_cb = bm_ignore_conflict;

        if (UMS_BM_RegisterCallbacks(&bm_cbs) == UMS_BM_STATUS_OK)
        {
            list_init(&f_bm_cb_list);

            (void)sem_init(&f_bm_cb_sem, 0, 0u); /* block until posted */

            f_bm_cb_thread = thread_start(bm_cb_thread, NULL);

            if (f_bm_cb_thread == -1)
            {
                DBG(("Callback thread failed to initialise\n"));
                (void)sem_destroy(&f_bm_cb_sem);
            }
            else
            {
                err = 0;
            }
        }
    }

    return err;
}

/* Terminate the Booking Manager mock */
int mock_bm_term(void)
{
    int err = 1;

    if (UMS_BM_Term() == UMS_BM_STATUS_OK)
    {
        err = 0;
    }

    (void)sem_post(&f_bm_cb_sem);
    thread_join(f_bm_cb_thread);

    return err;
}

/* Gets return status of all callback functions set to OK */
void mock_bm_get_cbs_ret_status_ok(struct bm_cbs_ret_status *cbs_status)
{
    cbs_status->start_session_status = UMS_BM_STATUS_OK;
    cbs_status->stop_session_status = UMS_BM_STATUS_OK;
    cbs_status->book_by_sched_status = UMS_BM_STATUS_OK;
    cbs_status->book_by_time_status = UMS_BM_STATUS_OK;
    cbs_status->book_review_buffer_status = UMS_BM_STATUS_OK;
    cbs_status->book_by_prog_code_status = UMS_BM_STATUS_OK;
    cbs_status->book_series_status = UMS_BM_STATUS_OK;
    cbs_status->remove_booking_status = UMS_BM_STATUS_OK;
    cbs_status->unsubscribe_series_status = UMS_BM_STATUS_OK;
    cbs_status->stop_and_save_status = UMS_BM_STATUS_OK;
    cbs_status->resume_recording_status = UMS_BM_STATUS_OK;
    cbs_status->unlink_booking_status = UMS_BM_STATUS_OK;
    cbs_status->get_conflicts_status = UMS_BM_STATUS_OK;
    cbs_status->get_conflict_sess_hdl = UMS_BM_STATUS_OK;
    cbs_status->test_conflict_res_status = UMS_BM_STATUS_OK;
    cbs_status->commit_conflict_res_status = UMS_BM_STATUS_OK;
    cbs_status->ignore_conflict_status = UMS_BM_STATUS_OK;
}

/* Sets the callback statuses. Used by test suites to get particular calls to fail. */
void mock_bm_set_cbs_ret_status(struct bm_cbs_ret_status *cbs_status)
{
    f_cbs_ret_status = *cbs_status;
}

/* Sets the result (UPnP error code) of a booking action and gets the expected
 * BM request arguments */
int mock_bm_set_exp_result(const char *test_suite,
                           const char *test_name,
                           uint32_t upnp_error_code)
{
    int err = 0;
    char booking_req_filename[_POSIX_PATH_MAX];

    f_exp_bm_req.test_suite = test_suite;
    snprintf(f_exp_bm_req.test_name, sizeof(f_exp_bm_req.test_name),
             "%s_bm", test_name);
    f_exp_bm_req.upnp_error_code = upnp_error_code;

    (void)snprintf(booking_req_filename, sizeof(booking_req_filename),
                   RESOURCE_ROOT "%s/%s_bm_exp.xml", test_suite, test_name );

    err = ixmlLoadDocumentEx(booking_req_filename, &f_exp_bm_req.args);

    if (err)
    {
        DBG(("Failed to load XML document: error = %d\n", err));
    }

    return err;
}

/* Sets result of CreateRecordSchedule to be passed back into UMS */
void mock_bm_set_create_result(uint32_t booking_id,
                               uint32_t signup_id)
{
    f_exp_bm_req.booking_id = booking_id;
    f_exp_bm_req.signup_id = signup_id;
}

/* Sets result of [X_NDS_]GetRecordTaskConflicts to be passed back into UMS */
void mock_bm_set_get_cnf_result(uint32_t num_bookings,
                                uint32_t *bookings_list)
{
    f_exp_bm_req.num_bookings = num_bookings;
    f_exp_bm_req.bookings_list = bookings_list;
}
/* Sets result of X_NDS_TestConflictResolution or X_NDS_CommitConflictResolution
 * to be passed back into UMS */
void mock_bm_set_cnf_resol_result(SYSTEM_STATUS op_status)
{
    f_exp_bm_req.op_status = op_status;
}

/* Sets result of X_NDS_GetBookingConflictSessionHandle to be passed back into UMS */
void mock_bm_set_get_sess_hdl_result(uint32_t sess_hdl)
{
    f_exp_bm_req.sess_hdl = sess_hdl;
}

