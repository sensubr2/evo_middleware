/*
 * Copyright (c) NDS Limited 2012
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
#include <string.h>
#include <stdio.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "systemtime.h"

#include "ssm_upnp.h"

#include "ustring.h"
#include "ums_av.h"
#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_conv.h"
#include "ums_mdate.h"
#include "ums_ixml.h"
#include "ums_mem.h"
#include "ums_cfg.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "ums_cds_srs.h"

#include "ums_srss.h"
#include "ums_srs_upnp_err.h"
#include "ums_srs_priv.h"
#include "ums_srs_browse_priv.h"
#include "ums_srs_ssm.h"
#include "ums_srs_thread.h"
#include "ums_srs_state.h"
#include "ums_srs_xml.h"
#include "ums_srs_book.h"
#include "ums_srs.h"


/*****************
 * Local defines *
 *****************/

/** Minimum version supported by UnlinkRecordTask */
#define UNLINK_RT_VER_MIN 2u

/* Size of buffer needed to store max. size SRS Appendix D. date-time which is
 * yyyy-mm-ddThh:mm:ss+hh:mm
 */
#define DATE_TIME_BUFF_LEN 26u

/*****************
 * Local types   *
 *****************/

/** Defines the different types of booking action */
enum ums_srs_booking_action
{
    UMS_BOOK_UNDEF,
    UMS_BOOK_BY_SCHED,
    UMS_BOOK_BY_TIME,
    UMS_BOOK_BY_PROG_CODE,
    UMS_BOOK_BY_SERIES_LINK,
    UMS_BOOK_BY_REVIEW_BUFFER,
    UMS_BOOK_LASTVALUE
};

/** Defines booking actions invoked via Booking Manager */
enum ums_bm_action
{
    UMS_BM_ACTION_UNDEF,
    UMS_BM_ACTION_DELETE_SCHEDULE,
    UMS_BM_ACTION_RECORD_ACTION,
    UMS_BM_ACTION_LASTVALUE
};

/** RecordScheduleParts XML is parsed into the following generic structure.
 * Valid fields are dependent on the srs_booking_action member and are as follows:
 *
 * UMS_BOOK_BY_SCHED        locator
 *                          booking_type
 *
 * UMS_BOOK_BY_TIME         locator
 *                          title
 *                          mdate
 *                          duration
 *                          booking_type
 *                          recording_limits
 *
 * UMS_BOOK_BY_PROG_CODE    prog_code
 *
 * UMS_BOOK_BY_SERIES_LINK  series_id
 *                          rec_task_id
 *                          recording_limits
 */
struct ums_booking_req
{
    enum ums_srs_booking_action srs_booking_action;
    SYSTEMLOCATOR_Handle locator;
    UMS_String title;
    struct UMS_BM_Mdate *mdate;
    uint32_t duration;
    enum UMS_BM_BookingType booking_type;
    uint32_t series_id;
    uint32_t rec_task_id;
    struct UMS_BM_RecLimits recording_limits;
    UMS_String prog_code;
    UMS_String desired_record_quality;
    UMS_String offer_id;
};

/** Prototype for function that parses RecordScheduleParts for a particular
 *  booking action. */
typedef int32_t (*get_book_params_fn)(SYSTEMUTIL_XML_Node_t parts,
                                      struct ums_booking_req *booking_req);

/** Maps SRS class name to appropriate parsing function */
struct ums_class_action_map
{
    const UMS_String class_name;
    get_book_params_fn get_book_params;
};

/** Contains info used to generate SSM booking response */
struct ums_booking_response
{
    struct ums_srsssm_action *handle;
    const UMS_String namespace;
    SYSTEMUTIL_XML_Node_t response;
    enum ums_srs_booking_action srs_booking_action;
    bool x_nds;
    uint32_t booking_id;
    uint32_t signup_id;
    int32_t upnp_error_code;
    UMS_String program_code;
    UMS_String offer_id;
    SYSTEMLOCATOR_Handle locator;
};

/** info to generate an SSM success/failure response */
struct ums_status_response
{
    enum ums_bm_action bm_action;
    struct ums_srsssm_action *handle;
    SYSTEMUTIL_XML_Node_t response;
    int32_t upnp_error_code;
    uint32_t booking_id;
};

/*******************/
/* Local functions */
/*******************/

/** Returns the RecordScheduleParts node from the received request.
 *
 * The received request is of the form:
 *
 * <u:CreateRecordSchedule xmlns:u="urn:schemas-upnp-org:service:ScheduledRecording:2">
 *     <Elements>
 *         Escaped SRS doc containing RecordScheduleParts
 *     /Elements>
 * </u:CreateRecordSchedule>
 *
 * This function extracts the escaped SRS doc which is of the form:
 *
 * <srs>
 *     <item id="xxx">
 *         RecordScheduleParts elements
 *     </item>
 * </srs>
 *
 * The <item> node is returned.
 *
 * @param[in] request - CreateRecordSchedule XML document.
 *
 * @param[out] item_node - <item> node contained within <srs> doc or NULL.
 *
 * @return SRS or SSM UPNP error code
 */
static int32_t GetRecordScheduleParts(SYSTEMUTIL_XML_Node_t request,
                                      SYSTEMUTIL_XML_Node_t *item_node)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
    SYSTEMUTIL_XML_Node_t rec_sched_parts = NULL;
    SYSTEMUTIL_XML_Document_t parts_doc;
    const UMS_String parts;
    UMS_DECLARE_FN();

    /* get the RecordScheduleParts doc */
    parts = UMS_IXML_NodeGetChildElementValue(request, U("Elements"));

    if (parts != NULL)
    {
        upnp_error_code = SRS_E_INVALID_SYNTAX;
        if (SYSTEM_STATUS_IS_OK(UMS_IXML_ParseBuffer(parts,
                                                     &parts_doc)))
        {
            SYSTEMUTIL_XML_Element_t srs_ele;

            /* check the root element is <srs> then get the <item> element
             * which contains the RecordScheduleParts.
             */
            srs_ele = UMS_IXML_DocGetFirstElement(parts_doc);

            if (srs_ele != NULL)
            {
                if (UMS_SRSS_XML_ValidateNode((SYSTEMUTIL_XML_Node_t)srs_ele,
                                               U(NSURI_AV_SRS),
                                               U("srs"))
                            == UMS_STATUS_OK)
                {
                    rec_sched_parts = UMS_IXML_NodeGetChildNode((SYSTEMUTIL_XML_Node_t)srs_ele,
                                                                 U("item"));
                }
            }

            if (rec_sched_parts == NULL)
            {
                SYSTEMUTIL_XML_Document_free(parts_doc);
            }
        }
    }

    *item_node = rec_sched_parts;
    if (rec_sched_parts == NULL)
    {
        UMS_LOG_ERROR(("Failed to get RecordScheduleParts, upnp_err %d",
                       upnp_error_code));
    }
    else
    {
        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    return upnp_error_code;
}

/** Parses <title> element to get the title.
 *
 * A missing <title> element is illegal so we will not honour the request. A
 * missing title string (in the <title> element) is legal and we will treat the
 * title as an empty string.
 *
 * @param[in] parts - <item> node of RecordScheduleParts.
 *
 * @param[out] booking_title - booking title. Must be freed with UMS_SV_free().
 *
 * @return SRS or SSM UPNP error code
 */
static int32_t ParseBookingTitle(SYSTEMUTIL_XML_Node_t parts,
                                 UMS_String *booking_title)
{
    int32_t upnp_error_code = SRS_E_REQ_PROPERTY;
    SYSTEMUTIL_XML_Node_t title_node;
    UMS_DECLARE_FN();

    /* Get the <title> element from the schedule parts. */

    title_node = UMS_IXML_NodeGetChildNode(parts, U("title"));

    if (title_node != NULL)
    {
        const UMS_String title;

        /* Get the title string. If title is not set, we just accept it as an
         * empty title.
         */
        title = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)title_node);
        if (title == NULL)
        {
            /* just the null terminator */
            UMS_String empty_string = UMS_SV_alloc(1u);
            empty_string[0] = 0u;
            *booking_title = empty_string;
        }
        else
        {
            /* plus 1 for null terminator */
            size_t title_bufsize = ustrlen(title) + 1u;
            *booking_title = UMS_SV_alloc(title_bufsize);
            (void)snprintf((char *)*booking_title, title_bufsize, "%s", title);
        }

        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }
    else
    {
        UMS_LOG_ERROR(("No title specified"));
    }

    return upnp_error_code;
}


/** Parses <recordDestination> element to get the booking type.
 *
 * @param[in] parts - <item> node of RecordScheduleParts.
 *
 * @param[out] booking_type - type of booking i.e. record or reminder.
 *
 * @return SRS or SSM UPNP error code
 */
static int32_t ParseBookingType(SYSTEMUTIL_XML_Node_t parts,
                                enum UMS_BM_BookingType *booking_type)
{
    int32_t upnp_error_code = SRS_E_REQ_PROPERTY;
    SYSTEMUTIL_XML_Node_t rec_dest_node;
    UMS_DECLARE_FN();

    rec_dest_node = UMS_IXML_NodeGetChildNode(parts, U("recordDestination"));

    if (rec_dest_node != NULL)
    {
        const UMS_String media_type;

        media_type = SYSTEMUTIL_XML_Element_getAttribute(
                            (SYSTEMUTIL_XML_Element_t)rec_dest_node,
                            U("mediaType"));

        if (media_type != NULL)
        {
            if ((ustrcmp(media_type, U("HDD")) == 0) && (UMS_SRSS_GetPVRMode() == UMS_SRS_PVR_MODE_PVR))
            {
                *booking_type = UMS_BM_BOOKING_TYPE_RECORD;
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
            else if (ustrcmp(media_type, U("REMINDER")) == 0)
            {
                *booking_type = UMS_BM_BOOKING_TYPE_REMIND;
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
            else
            {
                upnp_error_code = SRS_E_INVALID_VALUE;
                UMS_LOG_WARN(("Unrecoginized mediaType: %s", media_type));
            }
        }
        else
        {
            UMS_LOG_WARN(("Failed to get mediaType"));
        }
    }
    else
    {
        UMS_LOG_WARN(("Failed to get recordDestination"));
    }

    return upnp_error_code;
}

/** Extracts the value of <scheduledCDSObjectID>.
  *
  * @param[in] parts - <item> node of RecordScheduleParts.
  *
  * @param[out] oid - element value.
  *
  * @return SRS or SSM UPNP error code
  */
static int32_t ExtractObjectID(SYSTEMUTIL_XML_Node_t parts,
                               const UMS_String *oid)
 {
     int32_t upnp_error_code = SRS_E_REQ_PROPERTY;

     *oid = UMS_IXML_NodeGetChildElementValue(parts, U("scheduledCDSObjectID"));

     if (*oid != NULL)
     {
         upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
     }

     return upnp_error_code;
 }

/** Parses <scheduledCDSObjectID> to produce locator.
 *
 * @note For failure scenarios allocated resources will be freed
 * in #UMS_SRSS_CreateSchedule.
 *
 * @param[in] parts - <item> node of RecordScheduleParts.
 *
 * @param[in] loc_prefix - expected locator prefix.
 *
 * @param[in] loc_prefix_len - expected locator prefix length.
 *
 * @param[out] locator - equivalent locator for <scheduledCDSObjectID>.
 *
 * @return SRS or SSM UPNP error code
 */
 static int32_t ExtractLocFromObjectID(SYSTEMUTIL_XML_Node_t parts,
                                       const UMS_String loc_prefix,
                                       size_t loc_prefix_len,
                                       SYSTEMLOCATOR_Handle *locator)
{
    int32_t upnp_error_code = SRS_E_REQ_PROPERTY;
    const UMS_String cds_obj_id;
    UMS_DECLARE_FN();

    upnp_error_code = ExtractObjectID(parts, &cds_obj_id);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        struct cds_obj_id obj_id;

        upnp_error_code = UMS_CDSS_ParseObjectID(cds_obj_id, &obj_id);

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            /* we expect it to have the format prefix : locator id */
            if (obj_id.container_id[0] == 0u)
            {
                upnp_error_code = SRS_E_INVALID_VALUE;

                if (ustrncmp(obj_id.prefix, loc_prefix, loc_prefix_len) == 0)
                {
                    if (UMS_parseLocator(obj_id.locator_id, locator)
                            == UMS_STATUS_OK)
                    {
                        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Unexpected loc prefix %s, expected %s",
                                    obj_id.prefix, loc_prefix));
                }
            }
            else
            {
                UMS_LOG_WARN(("Unexpected format %s", cds_obj_id));
            }
            (void)UMS_SV_free(obj_id.container_id);
        }
    }

    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_ERROR(("Failed to parse scheduledCDSObjectID, upnp_err %d",
                       upnp_error_code));
    }

    return upnp_error_code;
}

/** Parses start time from srs:activePeriod property.
 *
 *  @param[in] start_time_str - srs:activePeriod start time string.
 *
 *  @param[out] start_time - corresponding start time or 0 if "NOW" was specified.
 *
 *  @retval UPnP error code.
 */
static int32_t ParseStartTimeDate(const UMS_String start_time_str,
                                  SYSTEMTIME_TIMEDATE *start_time)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_DECLARE_FN();

    /* Parse start date */
    if (ustrcmp(start_time_str, "NOW") == 0)
    {
        *start_time = 0u;
    }
    else
    {
        if (UMS_parseUtcTime(start_time_str,
                             true,
                             start_time)
                             != UMS_STATUS_OK)
        {
            UMS_LOG_WARN(("Failed to parse start time : %s", start_time_str));
            upnp_error_code = SRS_E_INVALID_VALUE;
        }
    }

    return upnp_error_code;
}

/** Parses end time from srs:activePeriod property.
 *
 *  @param[in] end_time_str - srs:activePeriod end time string.
 *
 *  @param[out] end_time - corresponding end time or 0 if "INFINITY" was specified.
 *
 *  @retval UPnP error code.
 */
static int32_t ParseEndTimeDate(const UMS_String end_time_str,
                                SYSTEMTIME_TIMEDATE *end_time)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_DECLARE_FN();

    if (ustrcmp(end_time_str, "INFINITY") == 0)
    {
        *end_time = 0u;
    }
    else
    {
        if (UMS_parseUtcTime(end_time_str,
                             true,
                             end_time)
                             != UMS_STATUS_OK)
        {
            UMS_LOG_WARN(("Failed to parse end time : %s", end_time_str));
            upnp_error_code = SRS_E_INVALID_VALUE;
        }
    }

    return upnp_error_code;
}

/** Parses srs:activePeriod property to get start and end times.
 *
 *  @param[in] active_period_str - pointer to srs:activePeriod string.
 *
 *  @param[out] start_time - start time or 0 if "NOW" was specified.
 *
 *  @param[out] end_time - end time or 0 if "INFINITY" was specified.
 *
 *  @retval UPnP error code.
 */
static int32_t ParseActivePeriod(const UMS_String active_period_str,
                                 SYSTEMTIME_TIMEDATE *start_time,
                                 SYSTEMTIME_TIMEDATE *end_time)
{
    int32_t upnp_error_code;
    uint8_t start_time_str[DATE_TIME_BUFF_LEN];
    UMS_String end_time_str;
    UMS_String separator;
    UMS_DECLARE_FN();

    /* This should have the format (date-time|'NOW') '/' (date-time|'INFINITY').
     * Split activePeriod into start and end date/time parts.
     */
    separator = ustrchr(active_period_str, '/');

    if (separator == NULL)
    {
        UMS_LOG_WARN(("Invalid activePeriod - %s", active_period_str));
        upnp_error_code = SRS_E_INVALID_VALUE;
    }
    else
    {
        size_t start_time_str_len;
        ptrdiff_t diff;

        ALLOW_POINTER_ARITHMETIC();

        diff = separator - active_period_str;
        start_time_str_len = (size_t)diff;

        if (start_time_str_len > (DATE_TIME_BUFF_LEN - 1u))
        {
            UMS_LOG_WARN(("Start date-time too long : %s", active_period_str));
            upnp_error_code = SRS_E_INVALID_VALUE;
        }
        else
        {
            (void)ustrncpy(start_time_str, active_period_str, start_time_str_len);
            start_time_str[start_time_str_len] = 0u;

            /* skip the '/' separator so that we're pointing to the end time */
            end_time_str = separator + 1u;

            upnp_error_code =  ParseStartTimeDate(start_time_str,
                                                  start_time);

            /* Parse end date */
            if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                upnp_error_code = ParseEndTimeDate(end_time_str,
                                                   end_time);
            }
        }
    }

    return upnp_error_code;
}

/** Parses optional srs:activePeriod and srs:totalDesiredRecordTasks properties.
 *
 *  @param[in] parts - RecordScheduleParts node.
 *
 *  @param[out] rec_limits - recording limits as per parsed properties.
 *
 *  @param[out] rec_limits_present - true if srs:totalDesiredRecordTasks or
 *              srs:activePeriod was present in the RSP.
 *
 *  @return UPnP error code.
 */
static int32_t ParseRecordingLimits(SYSTEMUTIL_XML_Node_t parts,
                                    struct UMS_BM_RecLimits *rec_limits,
                                    bool *rec_limits_present)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    const UMS_String total_rec_tasks_str;
    const UMS_String active_period_str;
    bool limits_present = false;
    UMS_DECLARE_FN();

    total_rec_tasks_str = UMS_IXML_NodeGetChildElementValue(parts,
                                                        U("totalDesiredRecordTasks"));

    if (total_rec_tasks_str != NULL)
    {
        limits_present = true;
        rec_limits->max_num_recordings = UMS_parseUint32(total_rec_tasks_str);
    }
    else
    {
        /* no totalDesiredRecordTasks specified */
        rec_limits->max_num_recordings = 0u;
    }

    active_period_str = UMS_IXML_NodeGetChildElementValue(parts,
                                                          U("activePeriod"));

    if (active_period_str == NULL)
    {
        /* no activePeriod specified */
        rec_limits->active_period_start = 0u;
        rec_limits->active_period_end = 0u;
    }
    else
    {
        limits_present = true;

        upnp_error_code = ParseActivePeriod(active_period_str,
                                            &rec_limits->active_period_start,
                                            &rec_limits->active_period_end);

        /* if end time has been specified we need to check that
         * end >= start. */
        if ((upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
            (rec_limits->active_period_end != 0u))
        {
            SYSTEMTIME_TIMEDATE start_time = rec_limits->active_period_start;

            if (start_time == 0u)
            {
                /* 0 means NOW so get current time */
                if (!SYSTEM_STATUS_IS_OK(SYSTEMTIME_GetTime(&start_time)))
                {
                    UMS_LOG_ERROR(("SYSTEMTIME_GetTime failed"));
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
            }

            if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                int32_t time_diff;

                if (!SYSTEM_STATUS_IS_OK(SYSTEMTIME_Compare(start_time,
                                                             rec_limits->active_period_end,
                                                             &time_diff)))
                {
                    UMS_LOG_ERROR(("SYSTEMTIME_Compare"));
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
                else
                {
                    if (time_diff == 1)
                    {
                        UMS_LOG_WARN(("activePeriod - end time < start time"));
                        upnp_error_code = SRS_E_INVALID_VALUE;
                    }
                }
            }
        }
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        *rec_limits_present = limits_present;
    }

    return upnp_error_code;
}

/** Gets the value of an element that has the form
 *
 * <item>
 *     <ele_name type="ele_type">value</ele_name_type>
 *
 * @param[in] parts - <item> node of RecordScheduleParts.
 *
 * @param[in] ele_name - name of element of interest.
 *
 * @param[in] ele_type_exp - expected value of "type" attribute.
 *
 * @param[out] ele_val - UMS_String value of element or NULL.
 *
 * @return SRS or SSM UPNP error code
 */
static int32_t GetEleValueByType(SYSTEMUTIL_XML_Node_t parts,
                                 const UMS_String ele_name,
                                 const UMS_String ele_type_exp,
                                 const UMS_String *ele_val)
{
    int32_t upnp_error_code = SRS_E_REQ_PROPERTY;
    const UMS_String ele_value = NULL;
    SYSTEMUTIL_XML_Node_t ele_node;
    UMS_DECLARE_FN();

    ele_node = UMS_IXML_NodeGetChildNode(parts, ele_name);

    if (ele_node != NULL)
    {
        const UMS_String ele_type;

        ele_type = SYSTEMUTIL_XML_Element_getAttribute(
                            (SYSTEMUTIL_XML_Element_t)ele_node,
                            U("type"));

        if (ele_type != NULL)
        {
            if (ustrcmp(ele_type, ele_type_exp) == 0)
            {
                ele_value = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)ele_node);
            }
            else
            {
                UMS_LOG_ERROR(("Expected type %s, got %s", ele_type_exp, ele_type));
            }

            if (ele_value == NULL)
            {
                upnp_error_code = SRS_E_INVALID_VALUE;
            }
        }
    }

    *ele_val = ele_value;
    if (ele_value == NULL)
    {
        UMS_LOG_ERROR(("Failed to get element %s with type %s", ele_name, ele_type_exp));
    }
    else
    {
        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    return upnp_error_code;
}

/** Parses srs:desiredRecordQuality property by validating the type
 *
 *  @param[in] parts - <item> node of RecordScheduleParts.
 *
 *  @param[out] desired_rec_quality - desiredRecordQuality value if specified and type is
 *                                    not DEFAULT else NULL
 *
 *  @retval UPnP error code.
 */

static int32_t ParseDesiredRecQuality(SYSTEMUTIL_XML_Node_t parts,
                                      UMS_String *desired_rec_quality)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    const UMS_String rec_quality_str = NULL;
    UMS_DECLARE_FN();

    /* Initialise output parameter */
    *desired_rec_quality = NULL;

    /* Check if we have a desiredRecordQuality parameter of vendor defined type */
    upnp_error_code = GetEleValueByType(parts,
                                        U("desiredRecordQuality"),
                                        UMS_SRSS_GetDesiredRecQualityType(),
                                        &rec_quality_str);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        /* plus 1 for null terminator */
        size_t bufsize = ustrlen(rec_quality_str) + 1u;
        *desired_rec_quality = UMS_SV_alloc(bufsize);
        if (NULL != *desired_rec_quality)
        {
            (void)ustrncpy(*desired_rec_quality, rec_quality_str, bufsize);
        }
        else
        {
            UMS_LOG_ERROR(("Memory allocation failed !!!"));
            upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
    }
    else if (upnp_error_code == SRS_E_INVALID_VALUE)
    {
        /* Check whether DEFAULT type is specified */
        upnp_error_code = GetEleValueByType(parts,
                                            U("desiredRecordQuality"),
                                            U("DEFAULT"),
                                            &rec_quality_str);

        if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Invalid desiredRecordQuality type specified "));
        }
    }
    else
    {
        /* desiredRecordQuality is optional so ignore if its not specified */
        UMS_LOG_INFO(("desiredRecordQuality not specified"));
        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    return upnp_error_code;
}


/** Parses RecordScheduleParts to get parameters for booking by CDS object ID.
 *
 * @note For failure scenarios allocated resources will be freed
 * in #UMS_SRSS_CreateSchedule.
 *
 * @param[in] parts - RecordScheduleParts node.
 *
 * @param[out] booking_req - BM booking parameters.
 *
 * @return SRS or SSM UPNP error code
 */
static int32_t GetBookBySchedParams(SYSTEMUTIL_XML_Node_t parts,
                                    struct ums_booking_req *booking_req)
{
    int32_t upnp_error_code;
    const UMS_String prefix;
    size_t prefix_len;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();
    UMS_DECLARE_FN();

    if (bm_cbs->book_by_sched_cb == NULL)
    {
        UMS_LOG_WARN(("book_by_sched_cb not supported"));
        upnp_error_code = SRS_E_INVALID_VALUE;
    }
    else
    {
        booking_req->srs_booking_action = UMS_BOOK_BY_SCHED;

        UMS_SRSS_GetEpgCDSPrefix(&prefix, &prefix_len);

        if (prefix_len == 0u)
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            UMS_LOG_WARN(("EPG container not configured "));
        }
        else
        {
            upnp_error_code = ExtractLocFromObjectID(parts,
                                                     prefix,
                                                     prefix_len,
                                                     &booking_req->locator);
        }

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_error_code = ParseBookingType(parts, &booking_req->booking_type);
        }

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_error_code = ParseDesiredRecQuality(parts,
                                                     &booking_req->desired_record_quality);
        }
    }

    return upnp_error_code;
}

/** Parses RecordScheduleParts to get parameters for booking by time and review
 *  buffer.
 *
 * @note For failure scenarios allocated resources will be freed
 * in #UMS_SRSS_CreateSchedule.
 *
 * @param[in] parts - RecordScheduleParts node.
 *
 * @param[out] booking_req - BM booking parameters.
 *
 * @return SRS or SSM UPNP error code
 */
static int32_t GetBookByNonEPGParams(SYSTEMUTIL_XML_Node_t parts,
                                     struct ums_booking_req *booking_req)
{
    bool rec_limits_present;
    int32_t upnp_error_code;
    const UMS_String cds_obj_id;
    struct cds_obj_id obj_id;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();

    UMS_DECLARE_FN();

    upnp_error_code = ExtractObjectID(parts, &cds_obj_id);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = UMS_CDSS_ParseObjectID(cds_obj_id, &obj_id);

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            /* we expect it to have the format prefix : locator id */
            if (obj_id.container_id[0] == 0u)
            {
                const UMS_String prefix;
                size_t prefix_len;

                /* Note: the appropriate container must be configured so we
                 * can add the required property srs:scheduledCDSObjectID in
                 * the booking response. */

                /* First check to see if it is an object in the services container.
                 * If it is then this is a manual booking. */
                UMS_SRSS_GetServicesCDSPrefix(&prefix, &prefix_len);

                if (prefix_len != 0u)
                {
                    if (ustrncmp(obj_id.prefix, prefix, prefix_len) == 0)
                    {
                        if (bm_cbs->book_by_time_cb == NULL)
                        {
                            UMS_LOG_WARN(("book_by_time_cb not supported"));
                            upnp_error_code = SRS_E_INVALID_VALUE;
                        }
                        else
                        {
                            booking_req->srs_booking_action = UMS_BOOK_BY_TIME;

                            if (UMS_parseLocator(obj_id.locator_id,
                                                 &booking_req->locator) == UMS_STATUS_OK)
                            {
                                upnp_error_code = ParseBookingType(parts,
                                                                   &booking_req->booking_type);
                            }
                            else
                            {
                                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                                UMS_LOG_ERROR(("UMS_parseLocator failed for %s",
                                                obj_id.locator_id));
                            }
                        }
                    }
                }

                if ((upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
                    (booking_req->srs_booking_action == UMS_BOOK_UNDEF))
                {
                    /* Is this an object in the review buffer container?
                     * If it is then this is a review buffer booking. */
                    UMS_SRSS_GetReviewBuffCDSPrefix(&prefix, &prefix_len);

                    if (prefix_len != 0u)
                    {
                        if (ustrncmp(obj_id.prefix, prefix, prefix_len) == 0)
                        {
                            if (bm_cbs->book_review_buffer_cb == NULL)
                            {
                                UMS_LOG_WARN(("book_review_buffer_cb not supported"));
                                upnp_error_code = SRS_E_INVALID_VALUE;
                            }
                            else
                            {
                                booking_req->srs_booking_action = UMS_BOOK_BY_REVIEW_BUFFER;

                                if (UMS_parseLocator(obj_id.locator_id,
                                                     &booking_req->locator) != UMS_STATUS_OK)
                                {
                                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                                    UMS_LOG_ERROR(("UMS_parseLocator failed for %s",
                                                    obj_id.locator_id));
                                }
                            }
                        }
                    }

                }

                if ((upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
                    (booking_req->srs_booking_action == UMS_BOOK_UNDEF))
                {
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    UMS_LOG_WARN(("Unrecognised object prefix %s", obj_id.prefix));
                }
            }
            else
            {
                UMS_LOG_WARN(("Unexpected format %s", cds_obj_id));
            }
            (void)UMS_SV_free(obj_id.container_id);
        }
        else
        {
            UMS_LOG_ERROR(("Failed to parse CDS obj id : %s", cds_obj_id));
            upnp_error_code = SRS_E_INVALID_VALUE;

        }
    }

    /* If it's a review buffer booking we still parse the scheduledStartDateTime
     * and duration even though they are not passed to the Booking Manager as
     * these fields are mandatory in the request
     */
    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        SYSTEMUTIL_XML_NodeList_t nl;

        /* scheduledStartDateTime property can be multi-valued so we need
         * to get each value then merge them into a single multi-date */
        nl = SYSTEMUTIL_XML_Element_getElementsByTagName(
                 (SYSTEMUTIL_XML_Element_t) parts, U("scheduledStartDateTime"));

        if (nl != NULL)
        {
            uint32_t num_nodes;
            uint32_t idx;
            SYSTEMUTIL_XML_Node_t node;
            const UMS_String start_date;
            struct UMS_BM_Mdate *mdate;

            booking_req->mdate = NULL;

            num_nodes = SYSTEMUTIL_XML_NodeList_length(nl);

            for (idx = 0u; idx < num_nodes; idx++)
            {
                node = SYSTEMUTIL_XML_NodeList_item(nl, idx);

                if (node != NULL)
                {
                    start_date = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

                    if (start_date != NULL)
                    {
                        mdate = UMS_MD_Read(start_date);

                        if (mdate != NULL)
                        {
                            if (booking_req->mdate == NULL)
                            {
                                booking_req->mdate = mdate;
                            }
                            else
                            {
                                SYSTEM_STATUS status = UMS_MD_Merge(booking_req->mdate,
                                                                    mdate);
                                (void)UMS_MD_Destroy(mdate);

                                if (status != UMS_STATUS_OK)
                                {
                                    (void)UMS_MD_Destroy(booking_req->mdate);
                                    booking_req->mdate = NULL;
                                    break;
                                }
                            }
                        }

                    }
                }
            }

            if (booking_req->mdate != NULL)
            {
                const UMS_String duration;

                duration = UMS_IXML_NodeGetChildElementValue(parts, U("scheduledDuration"));

                if (duration != NULL)
                {
                    /* For review buffer booking this will be set to INFINITY.
                     * Just set it to 0 as this value is not passed to the
                     * Booking Manager. */
                    if (ucstrcmp("INFINITY", duration) == 0)
                    {
                        booking_req->duration = 0u;
                    }
                    else
                    {
                        booking_req->duration = UMS_parseDuration(duration);
                    }

                    upnp_error_code = ParseBookingTitle(parts,
                                                        &booking_req->title);
                }
                else
                {
                    upnp_error_code = SRS_E_REQ_PROPERTY;
                    UMS_LOG_WARN(("Failed to get scheduledDuration"));
                }
            }
            else
            {
                upnp_error_code = SRS_E_INVALID_VALUE;
                UMS_LOG_WARN(("Failed to get date"));
            }
        }
        else
        {
            upnp_error_code = SRS_E_REQ_PROPERTY;
            UMS_LOG_WARN(("Failed to get scheduledStartDateTime"));
        }
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        /* For manual recordings the optional properties srs:totalDesiredRecordTasks
         * and srs:activePeriod can be specified. */
        upnp_error_code = ParseRecordingLimits(parts,
                                               &booking_req->recording_limits,
                                               &rec_limits_present);

        /* We don't expect them to be specified for review buffer bookings. */
        if ((upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
            (booking_req->srs_booking_action == UMS_BOOK_BY_REVIEW_BUFFER) &&
            (rec_limits_present == true))
        {
            upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
            UMS_LOG_WARN(("record limits specified for review buffer booking"));
        }
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = ParseDesiredRecQuality(parts,
                                                 &booking_req->desired_record_quality);
    }

    return upnp_error_code;
}

/** Parses RecordScheduleParts for a programme code booking.
 *
 * @param[in] parts - RecordScheduleParts node.
 *
 * @param[out] booking_req - BM booking parameters.
 *
 * @return SRS or SSM UPNP error code
 */
static int32_t GetBookByProgCodeParams(SYSTEMUTIL_XML_Node_t parts,
                                       struct ums_booking_req *booking_req)
{
    int32_t upnp_error_code;
    const UMS_String prog_code;
    const UMS_String offer_id;
    size_t offer_id_str_len = 0;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();

    UMS_DECLARE_FN();

    if (bm_cbs->book_by_prog_code_cb == NULL)
    {
        UMS_LOG_WARN(("book_by_prog_code_cb not supported"));
        upnp_error_code = SRS_E_INVALID_VALUE;
    }
    else
    {
        booking_req->srs_booking_action = UMS_BOOK_BY_PROG_CODE;

        upnp_error_code = GetEleValueByType(parts,
                                            U("scheduledProgramCode"),
                                            UMS_SRSS_GetProgCodeType(),
                                            &prog_code);

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            if (prog_code == NULL)
            {
                upnp_error_code = SRS_E_INVALID_VALUE;
                UMS_LOG_WARN(("Null scheduledProgramCode"));
            }
            else
            {
                size_t prog_code_str_len = ustrlen(prog_code);

                /* add 1 for null terminator */
                booking_req->prog_code = UMS_SV_alloc(prog_code_str_len + 1u);

                if (booking_req->prog_code != NULL)
                {
                    /* add 1 so it's null terminated */
                    (void)ustrncpy(booking_req->prog_code,
                                   prog_code,
                                   prog_code_str_len + 1u);
                }
                else
                {
                    upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
                    UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                }
            }
        }
        else
        {
            UMS_LOG_WARN(("Failed to get scheduledProgramCode"));
        }

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            offer_id = UMS_IXML_NodeGetChildElementValue(parts, U("X_offerId"));
            if (offer_id != NULL)
            {
                offer_id_str_len = ustrlen(offer_id);
                /* add 1 for null terminator */
                booking_req->offer_id = UMS_SV_alloc(offer_id_str_len + 1u);
                if (booking_req->offer_id != NULL)
                {
                    /* add 1 so it's null terminated */
                    (void)ustrncpy(booking_req->offer_id,
                                   offer_id,
                                   offer_id_str_len + 1u);
                }
                else
                {
                    upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
                    UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                }
            }
            else
            {
                booking_req->offer_id = NULL;
            }
        }

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_error_code = ParseDesiredRecQuality(parts,
                                                    &booking_req->desired_record_quality);
        }
    }

    return upnp_error_code;
}

/** Parses RecordScheduleParts for a series link booking.
 *
 * @param[in] parts - RecordScheduleParts node.
 *
 * @param[out] booking_req - BM booking parameters.
 *
 * @return SRS or SSM UPNP error code
 */
static int32_t GetBookBySeriesLinkParams(SYSTEMUTIL_XML_Node_t parts,
                                         struct ums_booking_req *booking_req)
{
    int32_t upnp_error_code;
    const UMS_String string;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();

    UMS_DECLARE_FN();

    if (bm_cbs->book_series_cb == NULL)
    {
        UMS_LOG_WARN(("book_series_cb not supported"));
        upnp_error_code = SRS_E_INVALID_VALUE;
    }
    else
    {
        booking_req->srs_booking_action = UMS_BOOK_BY_SERIES_LINK;

        upnp_error_code = GetEleValueByType(parts,
                                            U("matchingID"),
                                            UMS_SRSS_GetSeriesIDType(),
                                            &string);

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            booking_req->series_id = UMS_parseUint32(string);

            /* X_NDSRecordTaskID is NDS proprietary, and we need it */
            string = UMS_IXML_NodeGetChildElementValueNS(parts,
                                                 UMS_SRSS_GetProprietaryNSURI(),
                                                 U("X_NDSRecordTaskID"));
            if (string != NULL)
            {
                SYSTEM_STATUS status;

                status = UMS_SRSS_ParseRecordTaskID(string, &booking_req->rec_task_id);
                if (SYSTEM_STATUS_IS_OK(status))
                {
                    bool rec_limits_present;

                    /* For series link the optional properties srs:totalDesiredRecordTasks
                     * and srs:activePeriod can be specified. */
                    upnp_error_code = ParseRecordingLimits(parts,
                                                           &booking_req->recording_limits,
                                                           &rec_limits_present);
                }
                else
                {
                    upnp_error_code = SRS_E_INVALID_VALUE;
                    UMS_LOG_WARN(("Failed to extract record task ID"));
                }
            }
            else
            {
                upnp_error_code = SRS_E_REQ_PROPERTY;
                UMS_LOG_WARN(("Failed to get X_NDSRecordTaskID"));
            }
        }
        else
        {
            UMS_LOG_WARN(("Failed to get matchingID"));
        }

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_error_code = ParseDesiredRecQuality(parts,
                                                 &booking_req->desired_record_quality);
        }
    }

    return upnp_error_code;
}

/** Determines the type of booking i.e. schedule, manual etc. and gets the
 *  BM booking parameters.
 *
 * @param[in] request - CreateRecordSchedule request.
 *
 * @param[out] booking_req - BM booking parameters.
 *
 * @return SRS or SSM UPNP error code
 */
static int32_t DetermineBookingReqType(SYSTEMUTIL_XML_Node_t request,
                                       struct ums_booking_req *booking_req)
{
    static const struct ums_class_action_map class_action_map[4] =
    {
        {SRS_CDSEPG_CLASS_STR,      GetBookBySchedParams},
        {SRS_CDSNONEPG_CLASS_STR,   GetBookByNonEPGParams},
        {SRS_CONTENTID_CLASS_STR,   GetBookBySeriesLinkParams},
        {SRS_PROGRAMCODE_CLASS_STR, GetBookByProgCodeParams}
    };

    int32_t upnp_error_code;
    SYSTEMUTIL_XML_Node_t rec_sched_parts;
    UMS_DECLARE_FN();

    booking_req->srs_booking_action  = UMS_BOOK_UNDEF;
    booking_req->locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    booking_req->title = NULL;
    booking_req->mdate = NULL;
    booking_req->desired_record_quality = NULL;

    upnp_error_code = GetRecordScheduleParts(request, &rec_sched_parts);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const UMS_String class_name;
        SYSTEMUTIL_XML_Document_t parent_doc;

        /* get the class so that we know the type of booking */
        class_name = UMS_IXML_NodeGetChildElementValue((SYSTEMUTIL_XML_Node_t)rec_sched_parts,
                                                        U("class"));

        if (class_name != NULL)
        {
            uint32_t idx;

            for (idx = 0u; idx < ARRAY_SIZE(class_action_map); idx++)
            {
                if (ustrcmp(class_name,
                            class_action_map[idx].class_name) == 0)
                {
                    upnp_error_code = class_action_map[idx].get_book_params(rec_sched_parts,
                                                                            booking_req);

                    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        UMS_LOG_ERROR(("Failed to get booking params for class %s", class_name));
                    }
                    break;
                }
            }

            if (idx == ARRAY_SIZE(class_action_map))
            {
                upnp_error_code = SRS_E_INVALID_VALUE;
                UMS_LOG_ERROR(("Unknown class %s", class_name));
            }
        }
        else
        {
            upnp_error_code = SRS_E_REQ_PROPERTY;
            UMS_LOG_ERROR(("class missing"));
        }

        parent_doc = SYSTEMUTIL_XML_Node_getOwnerDocument(rec_sched_parts);

        if (parent_doc != NULL)
        {
            SYSTEMUTIL_XML_Document_free(parent_doc);
        }

    }
    else
    {
        UMS_LOG_ERROR(("Invalid booking request"));
    }

    return upnp_error_code;
}

/** Formats the CreateRecordScheduleResponse XML doc.
 *
 * @param[in] response - SSM response node.
 *
 * @param[in] namespace - The namespace required in the response
 * document. This should match the namespace in the request.
 *
 * @param[in] x_nds - true if this is a X_NDS_CreateRecordScheduleResponse
 *                    false if this is a CreateRecordScheduleResponse.
 *
 * @param[in] srs_obj_id - SRS object id for RecordSchedule.
 *
 * @param[in] srs_doc - SRS doc containing details of created RecordSchedule.
 * This document is freed by this function in error and success cases.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - successfully formatted response.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED - failed to format response.
 */
static int32_t FormatCreateScheduleResponse(SYSTEMUTIL_XML_Node_t response,
                                            const UMS_String namespace,
                                            bool x_nds,
                                            const UMS_String srs_obj_id,
                                            SYSTEMUTIL_XML_Document_t srs_doc)
{
    SYSTEMUTIL_XML_Element_t resp_ele;
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEM_STATUS st;
    const UMS_String action_resp_name;
    UMS_DECLARE_FN();

    action_resp_name = x_nds ? U("u:X_NDS_CreateRecordScheduleResponse") :
                               U("u:CreateRecordScheduleResponse");

    st = UMS_IXML_AppendNewChildElementNS(response,
                                 action_resp_name,
                                 U("xmlns:u"),
                                 namespace,
                                 &resp_ele);
    if (!SYSTEM_STATUS_IS_OK(st))
    {
        UMS_LOG_ERROR(("Failed to create <%s> element", action_resp_name));

        /* Free the document on error as well */
        SYSTEMUTIL_XML_Document_free(srs_doc);
    }
    else
    {
        SYSTEMUTIL_XML_Node_t resp_node = (SYSTEMUTIL_XML_Node_t)resp_ele;
        UMS_String result_string = UMS_IXML_DocumentToString(srs_doc);

        /* Release the document now to recover memory */
        SYSTEMUTIL_XML_Document_free(srs_doc);

        if (result_string == NULL)
        {
            UMS_LOG_ERROR(("Failed to render srs document to text"));
        }
        else if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                      resp_node,
                                      U("RecordScheduleID"),
                                      srs_obj_id,
                                      NULL)))
        {
            UMS_LOG_ERROR(("Failed to add RecordScheduleID"));
            UMS_IXML_FreeUMS_String(result_string);
        }
        else
        {
            st = UMS_IXML_AppendChildElementAndTextNode(resp_node,
                                               U("Result"),
                                               result_string,
                                               NULL);

            /* Free the UMS_String now. This potentially avoids
             * fragmentation caused by allocating strings for the
             * other nodes after result_string. */
            UMS_IXML_FreeUMS_String(result_string);

            if (!SYSTEM_STATUS_IS_OK(st))
            {
                UMS_LOG_ERROR(("Failed to create <Result> element"));
            }
            else if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNodeUInt(
                                              resp_node,
                                              U("UpdateID"),
                                              UMS_SRSS_ST_GetUpdateID(),
                                              NULL)))
            {
                UMS_LOG_ERROR(("Failed to create <UpdateID> element"));
            }
            else
            {
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
        }
    }

    return upnp_error_code;
}

/** Determines if the booking id is not actively recording.
 *
 * @param[in] booking_id - booking id.
 *
 * @return SSM UPNP error code
 */
static int32_t IsRecordingInactive(struct UMS_BM_RemoveSchedParams *remove_params)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEM_STATUS status;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    struct UMS_CAT_Booking_Info booking;
    uint32_t booking_id_index;
    UMS_DECLARE_FN();

    for (booking_id_index = 0; booking_id_index < remove_params->num_bookings; booking_id_index++)
    {
        status = cat_cbs->get_booking_info_cb(UMS_CDS_NULL_LIST_HANDLE,
                                              remove_params->booking_id_list[booking_id_index],
                                              &booking);
        if (status == UMS_CAT_STATUS_OK)
        {
            if ((booking.booking_state.state < UMS_CAT_ST_ACT_TRANS_FROMST) ||
                (booking.booking_state.state >= UMS_CAT_ST_ACT_NOTRECORDING))
            {
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
            else
            {
                upnp_error_code = SRS_E_ACTIVE_RT;
            }
            if (cat_cbs->free_booking_info_cb(&booking) != UMS_CAT_STATUS_OK)
            {
                UMS_LOG_ERROR(("Free booking info failed for booking %u",
                                remove_params->booking_id_list[booking_id_index]));
            }
        }
        else
        {
            if (status == UMS_CAT_STATUS_BOOKING_NOT_FOUND)
            {
                UMS_LOG_WARN(("Get_booking info - booking not found for %u",
                                remove_params->booking_id_list[booking_id_index]));
                upnp_error_code = SRS_E_INVALID_RT;
            }
            else
            {
                UMS_LOG_ERROR(("Get booking info failed for booking %u",
                                 remove_params->booking_id_list[booking_id_index]));
            }
        }
        if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Get booking info - booking actively recording/not found with upnp error %d", upnp_error_code));
            break;
        }
    }

    return upnp_error_code;
}

/** Get RemoveSchedParams from rec_sch_id 
 *
 * @param[in] sch_id - booking id.
 * @param[out] remove_params - booking id list.
 *
 * Note - Memory allocated here, caller should free
 * @return SSM UPNP error code
 */
static int32_t GetRemoveSchedParamsFromScheduleId(struct rec_sch_id *sch_id, 
                                                  struct UMS_BM_RemoveSchedParams *remove_params)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;

    UMS_DECLARE_FN();

    remove_params->num_bookings = 1;
    remove_params->booking_id_list = UMS_SV_alloc((remove_params->num_bookings)*sizeof(uint32_t));
    if(NULL != remove_params->booking_id_list)
    {
        *(remove_params->booking_id_list) = sch_id->id;
        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }
    else
    {
        UMS_LOG_ERROR(("UMS_SV_alloc failed."));
    }
    return upnp_error_code;
}

/** Delete a booking/list of bookings.
 *
 * This parses the recordScheduleParts XML contained within \p request to
 * determine the booking type i.e. schedule, manual, programme code or series
 * link and then makes the booking via the Booking Manager.
 *
 * @param[in] x_nds - false for DeleteRecordSchedule.
 *                    true for X_NDS_DeleteRecordSchedule.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - CreateRecordSchedule XML request.
 *
 * @param[in] response - Response XML document.
 */
static void DeleteSchedule(bool x_nds,
                    struct ums_srsssm_action *handle,
                    SYSTEMUTIL_XML_Node_t request,
                    SYSTEMUTIL_XML_Node_t response)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ACTION;
    const char *action = NULL;
    const UMS_String action_resp_name = NULL;
    const UMS_String ns;
    struct rec_sch_id sch_id = { 0 };
    struct ums_status_response *ssm_reply = NULL;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();
    uint32_t version;
    struct UMS_BM_RemoveSchedParams remove_params = {0};

    UMS_DECLARE_FN();

    action = x_nds ? "X_NDS_DeleteRecordSchedule" : "DeleteRecordSchedule";
    action_resp_name = x_nds ? U("u:X_NDS_DeleteRecordScheduleResponse") : U("u:DeleteRecordScheduleResponse");

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = UMS_SRSS_GetRecordScheduleId(request, &sch_id);
        upnp_error_code |= GetRemoveSchedParamsFromScheduleId(&sch_id, &remove_params);

        /* 
         * Check for RecordTaskIDs when RecordScheduleId is not present.
         * Both RecordTaskIDs and RecordScheduleId are mutual.
         */
        if (SRS_E_INVALID_RS == upnp_error_code)
        {
            upnp_error_code = UMS_SRSS_XNDSGetRecordTaskIds(request, &remove_params);
        }
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        if (SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(response,
                                        action_resp_name,
                                        U("xmlns:u"),
                                        ns,
                                        NULL)))
        {
            if (sch_id.signup == true)
            {
                ssm_reply = UMS_SV_alloc(sizeof(*ssm_reply));
                if (ssm_reply == NULL)
                {
                    UMS_LOG_ERROR(("UMS_SV_alloc failed."));
                }
                else
                {
                    ssm_reply->bm_action = UMS_BM_ACTION_DELETE_SCHEDULE;
                    ssm_reply->handle = handle;
                    ssm_reply->response = response;

                    if (bm_cbs->unsubscribe_series_cb(sch_id.id,
                            sch_id.cancel_option, ssm_reply) == UMS_BM_STATUS_OK)
                    {
                        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                    }
                    else
                    {
                        UMS_LOG_ERROR(("Unsubscribe series failed for %u", sch_id.id));
                        (void)UMS_SV_free(ssm_reply);
                    }
                }
            }
            else
            {
                upnp_error_code = IsRecordingInactive(&remove_params);
                if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    ssm_reply = UMS_SV_alloc(sizeof(*ssm_reply));
                    if (ssm_reply == NULL)
                    {
                        UMS_LOG_ERROR(("UMS_SV_alloc failed."));
                    }
                    else
                    {
                        ssm_reply->bm_action = UMS_BM_ACTION_DELETE_SCHEDULE;
                        ssm_reply->handle = handle;
                        ssm_reply->response = response;
                        if (bm_cbs->remove_booking_cb(&remove_params,
                                                      ssm_reply)
                                              == UMS_BM_STATUS_OK)
                        {
                            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                        }
                        else
                        {
                            UMS_LOG_ERROR(("Remove booking failed for %u", sch_id.id));
                            (void)UMS_SV_free(ssm_reply);
                        }
                    }
                }
                else
                {
                    if (upnp_error_code == SRS_E_INVALID_RT)
                    {
                        /* specified booking does not exist, however, as the
                         * booking was specified via a RecordScheduleID
                         * we need to return the invalid RecordScheduleID
                         * error code.
                         */
                        upnp_error_code = SRS_E_INVALID_RS;
                    }
                }
            }
        }
    }

    if(NULL != remove_params.booking_id_list)
    {
        (void)UMS_SV_free(remove_params.booking_id_list);
    }

    /* if the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }
    }
}

/** Called when BM indicates schedule deleted.
 *
 * @param[in] upnp_error_code - indicates whether removal was successfully done.
 *
 * @param[in] priv - contains SSM reply context.
 */
static void ScheduleDeleted(uint32_t upnp_error_code, void *priv)
{
    struct ums_status_response *ssm_reply = priv;

    UMS_DECLARE_FN();

    if (ssm_reply != NULL)
    {
        ssm_reply->upnp_error_code = (int32_t)upnp_error_code;

        if (ssm_reply->upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Schedule deletion failed with upnp err %d", ssm_reply->upnp_error_code));
        }

        /* Handle the response in the context of SRSS */
        if (UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_STATUS_RESPONSE,
                              ssm_reply,
                              sizeof(*ssm_reply)) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to post status response event"));

            if (UMS_SRSS_SSM_SendResponse(ssm_reply->handle,
                                          ssm_reply->response,
                                          SSM_UPNP_SOAP_E_ACTION_FAILED) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to send SSM response"));
            }
        }
    }
    else
    {
        UMS_LOG_ERROR(("NULL priv data"));
    }
}

/** Parses RecordTaskID to get the booking id.
 *
 * @param[in] request - RecordTask request.
 *
 * @param[out] booking id - address to store booking id.
 *
 * @return SSM UPNP error code
 */
static int32_t GetRTBookingId(SYSTEMUTIL_XML_Node_t request,
                              uint32_t *booking_id)
{
    int32_t upnp_error_code = SRS_E_INVALID_RT;
    const UMS_String srs_obj_id;

    srs_obj_id = UMS_IXML_NodeGetChildElementValue(request, U("RecordTaskID"));

    if (srs_obj_id != NULL)
    {
        SYSTEM_STATUS status;

        status = UMS_SRSS_ParseRecordTaskID(srs_obj_id, booking_id);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    return upnp_error_code;
}

/** Determines if the recording has completed i.e. in DONE phase.
 *
 * @param[in] booking_id - booking identifier.
 *
 * @retval #SSM_UPNP_SOAP_E_ACTION_SUCCESS - the recording has not completed.
 * @retval #SSM_UPNP_SOAP_E_ACTION_FAILED - the recording has completed.
 * @retval #SRS_E_INVALID_RT - the requested recordTask does not exist.
 * @retval #SRS_E_RT_DONE - the requested recordTask is in the DONE phase.
 */
static int32_t HasRecordingCompleted(uint32_t booking_id)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    struct UMS_CAT_Booking_Info booking;
    SYSTEM_STATUS status;
    UMS_DECLARE_FN();

    status = cat_cbs->get_booking_info_cb(UMS_CDS_NULL_LIST_HANDLE,
                                          booking_id,
                                          &booking);

    if (status == UMS_CAT_STATUS_OK)
    {
        if (booking.booking_state.state >= UMS_CAT_ST_DONE_FULL)
        {
            UMS_LOG_ERROR(("Recording %u in DONE phase", booking_id));
            upnp_error_code = SRS_E_RT_DONE;
        }
        else
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }

        if (cat_cbs->free_booking_info_cb(&booking) != UMS_CAT_STATUS_OK)
        {
            UMS_LOG_ERROR(("Free booking info failed for booking %u", booking_id));
        }
    }
    else
    {
        if (status == UMS_CAT_STATUS_BOOKING_NOT_FOUND)
        {
            UMS_LOG_WARN(("Get booking info - booking not found for %u", booking_id));
            upnp_error_code = SRS_E_INVALID_RT;
        }
        else
        {
            UMS_LOG_ERROR(("Get booking info failed for booking %u", booking_id));
        }
    }

    return upnp_error_code;
}

/** Called when BM indicates record action completed.
 *
 * @param[in] upnp_error_code - indicates whether action was successfully done.
 *
 * @param[in] priv - contains SSM reply context.
 */
static void RecordAction(uint32_t upnp_error_code, void *priv)
{
    struct ums_status_response *ssm_reply = priv;

    UMS_DECLARE_FN();

    if (ssm_reply != NULL)
    {
        ssm_reply->upnp_error_code = (int32_t)upnp_error_code;

        if (ssm_reply->upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Record action failed with upnp err %d", ssm_reply->upnp_error_code));
        }

        /* Handle the response in the context of SRSS */
        if (UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_STATUS_RESPONSE,
                              ssm_reply,
                              sizeof(*ssm_reply)) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to post status response event"));

            if (UMS_SRSS_SSM_SendResponse(ssm_reply->handle,
                                          ssm_reply->response,
                                          ssm_reply->upnp_error_code) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to send SSM response"));
            }
        }
    }
    else
    {
        UMS_LOG_ERROR(("NULL priv data"));
    }
}

static void GetDefaultValuesForReminderResponse(struct srs_rec_sched_params *rsp_def)
{
    rsp_def->title = "";
    rsp_def->recording_storage_unit = "REMINDER";
    rsp_def->recording_media_type = "REMINDER";
}

/** Creates a booking.
 *
 * This parses the recordScheduleParts XML contained within \p request to
 * determine the booking type i.e. schedule, manual, programme code or series
 * link and then makes the booking via the Booking Manager.
 *
 * @param[in] x_nds - false for CreateRecordSchedule.
 *                    true for X_NDS_CreateRecordSchedule.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - CreateRecordSchedule XML request.
 *
 * @param[in] response - Response XML document.
 */
static void CreateSchedule(bool x_nds,
                           struct ums_srsssm_action *handle,
                           SYSTEMUTIL_XML_Node_t request,
                           SYSTEMUTIL_XML_Node_t response)
{
    struct ums_booking_req booking_req = { UMS_BOOK_UNDEF };
    const char *action;
    const UMS_String ns;
    int32_t upnp_error_code;
    uint32_t version;

    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();

    UMS_DECLARE_FN();

    action = x_nds ? "X_NDS_CreateRecordSchedule" : "CreateRecordSchedule";

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);
    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = DetermineBookingReqType(request, &booking_req);
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        struct ums_booking_response *ssm_response;

        ssm_response = UMS_SV_alloc(sizeof(*ssm_response));

        if (ssm_response != NULL)
        {
            SYSTEM_STATUS status;

            ssm_response->handle = handle;
            ssm_response->namespace = ns;
            ssm_response->response = response;
            ssm_response->srs_booking_action = booking_req.srs_booking_action;
            ssm_response->upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            ssm_response->x_nds = x_nds;
            ssm_response->locator = SYSTEMLOCATOR_NULL_HANDLE;

            /* Cloning the locator to use it in BookingResponse */
            if (booking_req.locator != SYSTEMLOCATOR_NULL_HANDLE)
            {
                if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Clone(booking_req.locator,
                                                              &ssm_response->locator)))
                {
                    UMS_LOG_ERROR(("Failed to clone locator"));
                }
            }

            switch (booking_req.srs_booking_action)
            {
                case UMS_BOOK_BY_SCHED:
                {
                    struct UMS_BM_BookSchedParams book_by_sched_params;
                    book_by_sched_params.prog_loc = booking_req.locator;
                    book_by_sched_params.booking_type = booking_req.booking_type;
                    book_by_sched_params.conflict_res_supported = x_nds;
                    book_by_sched_params.desired_rec_quality = booking_req.desired_record_quality;

                    status = bm_cbs->book_by_sched_cb(&book_by_sched_params,
                                                      ssm_response);
                }
                break;

                case UMS_BOOK_BY_TIME:
                {
                    struct UMS_BM_BookTimeParams book_by_time_params;
                    book_by_time_params.ch_loc = booking_req.locator;
                    book_by_time_params.mdate = booking_req.mdate;
                    book_by_time_params.duration = booking_req.duration;
                    book_by_time_params.recording_limits = &booking_req.recording_limits;
                    book_by_time_params.title = booking_req.title;
                    book_by_time_params.booking_type = booking_req.booking_type;
                    book_by_time_params.conflict_res_supported = x_nds;
                    book_by_time_params.desired_rec_quality = booking_req.desired_record_quality;

                    status = bm_cbs->book_by_time_cb(&book_by_time_params,
                                                     ssm_response);
                }
                break;

                case UMS_BOOK_BY_SERIES_LINK:
                {
                    struct UMS_BM_BookSeriesParams book_series_params;

                    /* we need to hang on to the booking id,
                     * BM only returns the signup id.
                     */
                    ssm_response->booking_id = booking_req.rec_task_id;

                    book_series_params.series_id = booking_req.series_id;
                    book_series_params.booking_id = booking_req.rec_task_id;
                    book_series_params.recording_limits = &booking_req.recording_limits;
                    book_series_params.conflict_res_supported = x_nds;
                    book_series_params.desired_rec_quality = booking_req.desired_record_quality;

                    status = bm_cbs->book_series_cb(&book_series_params,
                                                    ssm_response);
                }
                break;

                case UMS_BOOK_BY_PROG_CODE:
                {
                    struct UMS_BM_BookProgCodeParams book_by_prog_code_params;
                    /* we need to hang on to the program code so that we can
                     * send it back in the response.
                     */
                    ssm_response->program_code = booking_req.prog_code;
                    ssm_response->offer_id = booking_req.offer_id;

                    book_by_prog_code_params.prog_code = booking_req.prog_code;
                    book_by_prog_code_params.conflict_res_supported = x_nds;
                    book_by_prog_code_params.desired_rec_quality = booking_req.desired_record_quality;
                    book_by_prog_code_params.offer_id = booking_req.offer_id;

                    status = bm_cbs->book_by_prog_code_cb(&book_by_prog_code_params,
                                                          ssm_response);

                    if (status == UMS_BM_STATUS_OK)
                    {
                        /* Set to NULL so that it doesn't get freed below */
                        booking_req.locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
                    }
                }
                break;

                case UMS_BOOK_BY_REVIEW_BUFFER:
                {
                    struct UMS_BM_BookReviewBuffParams book_rb_params;

                    book_rb_params.rb_loc = booking_req.locator;
                    book_rb_params.desired_rec_quality = booking_req.desired_record_quality;
                    book_rb_params.conflict_res_supported = x_nds;
                    status = bm_cbs->book_review_buffer_cb(&book_rb_params,
                                                           ssm_response);
                }
                break;

                default:
                    status = UMS_BM_STATUS_FAILED;
                    UMS_LOG_ERROR(("Unknown booking action %d",
                                  booking_req.srs_booking_action));
                    break;
            }

            if (status != UMS_BM_STATUS_OK)
            {
                UMS_LOG_ERROR(("Create schedule failed for booking action %d",
                               booking_req.srs_booking_action));

                if ((ssm_response->locator != SYSTEMLOCATOR_ILLEGAL_HANDLE) &&
                     (ssm_response->locator != SYSTEMLOCATOR_NULL_HANDLE))
                {
                    (void)SYSTEMLOCATOR_Delete(ssm_response->locator);
                }
                (void)UMS_SV_free(ssm_response);

                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
        else
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            UMS_LOG_ERROR(("UMS_SV_alloc failed"));
        }
    }

    /* free booking request resources */
    if ((booking_req.locator != SYSTEMLOCATOR_ILLEGAL_HANDLE) &&
         (booking_req.locator != SYSTEMLOCATOR_NULL_HANDLE))
    {
        (void)SYSTEMLOCATOR_Delete(booking_req.locator);
    }

    if (booking_req.mdate != NULL)
    {
        (void)UMS_MD_Destroy(booking_req.mdate);
    }

    if (booking_req.title != NULL)
    {
        (void)UMS_SV_free(booking_req.title);
    }

    if (booking_req.desired_record_quality != NULL)
    {
        (void)UMS_SV_free(booking_req.desired_record_quality);
    }

    if (booking_req.offer_id != NULL)
    {
        (void)UMS_SV_free(booking_req.offer_id);
    }


    /* if the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }
    }

}

/**********************/
/* Exported functions */
/**********************/

void UMS_SRSS_CreateSchedule(struct ums_srsssm_action *handle,
                             SYSTEMUTIL_XML_Node_t request,
                             SYSTEMUTIL_XML_Node_t response)
{
    CreateSchedule(false, handle, request, response);
}

void UMS_SRSS_XNDSCreateSchedule(struct ums_srsssm_action *handle,
                                 SYSTEMUTIL_XML_Node_t request,
                                 SYSTEMUTIL_XML_Node_t response)
{
    CreateSchedule(true, handle, request, response);
}

void UMS_SRSS_BookingComplete(uint32_t upnp_error_code,
                              void *priv,
                              uint32_t booking_id)
{
    struct ums_booking_response *ssm_response = priv;
    UMS_DECLARE_FN();

    if (ssm_response != NULL)
    {
        if (ssm_response->srs_booking_action == UMS_BOOK_BY_SERIES_LINK)
        {
            ssm_response->signup_id = booking_id;
        }
        else
        {
            ssm_response->booking_id = booking_id;
        }

        ssm_response->upnp_error_code = (int32_t)upnp_error_code;

        if ((int32_t)upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Booking failed with upnp error %u", upnp_error_code));
        }

        /* Handle the response in the context of SRSS */
        if (UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_BOOKING_RESPONSE,
                              ssm_response, sizeof(*ssm_response)) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to post booking response event"));

            if (UMS_SRSS_SSM_SendResponse(ssm_response->handle,
                                          ssm_response->response,
                                          SSM_UPNP_SOAP_E_ACTION_FAILED) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to send SSM response"));
            }
        }
        (void)UMS_SV_free(ssm_response);

    }
    else
    {
        UMS_LOG_ERROR(("NULL priv data"));
    }
}

void UMS_SRSS_BookingResponse(const void *payload)
{
    struct ums_booking_response *ssm_response;
    struct srs_rec_sched_params rsp;
    struct UMS_CAT_Booking_Info booking;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    int32_t upnp_error_code;
    SYSTEM_STATUS status_booking_info = UMS_CAT_STATUS_OK;

    UMS_DECLARE_FN();

    memset(&booking, 0, sizeof(booking));
    memset(&rsp, 0, sizeof(rsp));

    ssm_response = (struct ums_booking_response *)payload;
    upnp_error_code = ssm_response->upnp_error_code;

    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        /* we kept hold of the program code to use this in the response but
         * as we've failed, we need to delete it now. */
        if (ssm_response->srs_booking_action == UMS_BOOK_BY_PROG_CODE)
        {
            (void)UMS_SV_free(ssm_response->program_code);

            if ((ssm_response->offer_id) != NULL)
            {
                (void)UMS_SV_free(ssm_response->offer_id);
            }
        }
    }
    else
    {
        status_booking_info = cat_cbs->get_booking_info_cb(UMS_CDS_NULL_LIST_HANDLE,
                                     ssm_response->booking_id,
                                     &booking);

        rsp.title = booking.title;
        rsp.recording_storage_unit = booking.recording_storage_unit;
        rsp.recording_media_type = booking.recording_media_type;
        rsp.desired_rec_quality = booking.desired_rec_quality;
        rsp.task_count = 1u;
        rsp.signup = false;

        /* Reminder booking succeed in pure zapper mode. But fetching booking info from catalog failed.
         * So assigned default values
         */
        if ((status_booking_info == UMS_CAT_STATUS_FAILED) && (UMS_SRSS_GetPVRMode() == UMS_SRS_PVR_MODE_LIVE))
        {
            GetDefaultValuesForReminderResponse(&rsp);
            if (ssm_response->srs_booking_action == UMS_BOOK_BY_SCHED)
            {
                booking.u.cds_epg.event = ssm_response->locator;
            }
        }
        /* Check if there was a booking conflict or if a purchase is required */
        if (booking.booking_state.state == UMS_CAT_ST_IDLE_ATRISK)
        {
            UMS_LOG_INFO(("Conflict or purchase required : %u", booking.booking_state.task_err));
            rsp.abnormal_tasks_exist = true;
            rsp.task_err = booking.booking_state.task_err;
            rsp.scheduleState = UMS_CAT_SRS_SCH_STATE_ERROR;
        }
        else
        {
            rsp.scheduleState = UMS_CAT_SRS_SCH_STATE_OPER;
            rsp.task_err = UMS_CAT_TASK_ERR_UNDEF;
            rsp.abnormal_tasks_exist = false;
        }

        switch (ssm_response->srs_booking_action)
        {
            case UMS_BOOK_BY_SCHED:
                rsp.class_name = UMS_CAT_SRS_CLASS_CDSEPG;
                rsp.params.event = booking.u.cds_epg.event;
                break;

            case UMS_BOOK_BY_TIME:
            {
                struct UMS_CAT_Signup_Info signup;
                struct UMS_CAT_SignupCdsNonEpg *cds_non_epg = &signup.u.cds_non_epg;
                rsp.params.cdsnonepg.start_time = NULL;

                /* is this a recurring booking? */
                if (booking.u.cds_non_epg.signup_id != UMS_CAT_UNDEFINED_SIGNUP_ID)
                {
                    if (cat_cbs->get_signup_info_cb(UMS_CAT_NULL_LIST_HANDLE,
                                                    booking.u.cds_non_epg.signup_id,
                                                    &signup)
                                                    != UMS_CAT_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Get signup info failed for signup %u",
                                       booking.u.cds_non_epg.signup_id));
                        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                    else
                    {
                        rsp.params.cdsnonepg.recurring = true;
                        rsp.params.cdsnonepg.rec_limits = cds_non_epg->rec_limits;

                        if (cat_cbs->free_signup_info_cb(&signup) != UMS_CAT_STATUS_OK)
                        {
                            UMS_LOG_ERROR(("Free signup info failed for signup",
                                           booking.u.cds_non_epg.signup_id));
                        }
                    }
                }
                else
                {
                    rsp.params.cdsnonepg.recurring = false;
                    cds_non_epg->mdate.freq = UMS_BM_FREQ_ONCE;
                }

                if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    rsp.params.cdsnonepg.start_time = UMS_MD_Create(booking.time,
                                                                    cds_non_epg->mdate.days,
                                                                    cds_non_epg->mdate.freq);

                    if (rsp.params.cdsnonepg.start_time != NULL)
                    {
                        rsp.class_name = UMS_CAT_SRS_CLASS_CDSNONEPG;
                        rsp.params.cdsnonepg.is_manual_booking = true;
                        rsp.params.cdsnonepg.channel = booking.channel;
                        rsp.params.cdsnonepg.duration = booking.duration;
                    }
                    else
                    {
                        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                }
                break;
            }

            case UMS_BOOK_BY_REVIEW_BUFFER:
            {
                rsp.params.cdsnonepg.start_time = UMS_MD_Create(booking.time,
                                                                UMS_BM_DAY_UNDEF,
                                                                UMS_BM_FREQ_ONCE);

                if (rsp.params.cdsnonepg.start_time != NULL)
                {
                    rsp.class_name = UMS_CAT_SRS_CLASS_CDSNONEPG;
                    rsp.params.cdsnonepg.is_manual_booking = false;
                    rsp.params.cdsnonepg.duration = booking.duration;
                    rsp.params.cdsnonepg.review_buff_loc = booking.u.cds_non_epg.review_buff_loc;
                }
                else
                {
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
                break;
            }

            case UMS_BOOK_BY_PROG_CODE:
                rsp.class_name = UMS_CAT_SRS_CLASS_PROGRAMCODE;
                rsp.params.program_code.prog_code = ssm_response->program_code;
                rsp.params.program_code.offer_id = ssm_response->offer_id;
                break;

            case UMS_BOOK_BY_SERIES_LINK:
            {
                struct UMS_CAT_Signup_Info signup_info;
                struct UMS_CAT_SignupContentId *content_id = &signup_info.u.content_id;

                rsp.class_name = UMS_CAT_SRS_CLASS_CONTENTID;
                rsp.signup = true;

                if (cat_cbs->get_signup_info_cb(UMS_CAT_NULL_LIST_HANDLE,
                                                ssm_response->signup_id,
                                                &signup_info)
                                                == UMS_CAT_STATUS_OK)
                {
                    if (content_id->type == UMS_CAT_CT_SERIES)
                    {
                        rsp.task_count = signup_info.n_bookings;
                        rsp.params.series.series_id = content_id->id;
                        rsp.params.series.rec_limits = content_id->rec_limits;
                        if (cat_cbs->free_signup_info_cb(&signup_info) != UMS_CAT_STATUS_OK)
                        {
                            UMS_LOG_ERROR(("Failed to free info for signup %u",
                                           ssm_response->signup_id));
                        }
                    }
                    else
                    {
                        UMS_LOG_ERROR(("Not series id : type %d", content_id->type));
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Get signup info failed for %u",
                                    ssm_response->signup_id));
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
                break;
            }

            default:
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                UMS_LOG_ERROR(("Unknown booking action %u", ssm_response->srs_booking_action));
                break;
        }

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            SYSTEMUTIL_XML_Document_t srs_doc = NULL;
            uint32_t record_id;

            if (rsp.signup)
            {
                record_id = ssm_response->signup_id;
            }
            else
            {
                record_id = ssm_response->booking_id;
            }

            if (UMS_SRSS_GetRecordScheduleID(record_id,
                                             rsp.signup,
                                             rsp.srs_obj_id,
                                             sizeof(rsp.srs_obj_id)) != UMS_STATUS_OK)
            {
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                UMS_LOG_ERROR(("UMS_SRSS_GetRecordScheduleID failed"));
            }
            else if (UMS_SRSS_GetRecSchedSrsDoc(&rsp,
                                                &srs_doc) == UMS_STATUS_OK)
            {
                /* This call frees srs_doc */
                upnp_error_code = FormatCreateScheduleResponse(ssm_response->response,
                                                               ssm_response->namespace,
                                                               ssm_response->x_nds,
                                                               (UMS_String)rsp.srs_obj_id,
                                                               srs_doc);
            }
            else
            {
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }

            if (ssm_response->srs_booking_action == UMS_BOOK_BY_PROG_CODE)
            {
                (void)UMS_SV_free(rsp.params.program_code.prog_code);

                if ((rsp.params.program_code.offer_id) != NULL)
                {
                    (void)UMS_SV_free(rsp.params.program_code.offer_id);
                }
            }
            else
            {
                if ((ssm_response->srs_booking_action == UMS_BOOK_BY_TIME) ||
                    (ssm_response->srs_booking_action == UMS_BOOK_BY_REVIEW_BUFFER))
                {
                    (void)UMS_MD_Destroy(rsp.params.cdsnonepg.start_time);
                }
            }
        }

        if ((status_booking_info == UMS_CAT_STATUS_OK) && 
            (cat_cbs->free_booking_info_cb(&booking) != UMS_CAT_STATUS_OK))
        {
            UMS_LOG_ERROR(("Free booking info failed for booking %u",
                           ssm_response->booking_id));
        }
    }

    /* we kept clone of the locator to use this in the response.
     * we need to delete clone also now. */
    if ((ssm_response->locator != SYSTEMLOCATOR_ILLEGAL_HANDLE) &&
         (ssm_response->locator != SYSTEMLOCATOR_NULL_HANDLE))
    {
        (void)SYSTEMLOCATOR_Delete(ssm_response->locator);
    }

    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_ERROR(("Booking action %d failed", ssm_response->srs_booking_action));
    }

    if (UMS_SRSS_SSM_SendResponse(ssm_response->handle,
                                  ssm_response->response,
                                  upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }
}

void UMS_SRSS_DeleteSchedule(struct ums_srsssm_action *handle,
                             SYSTEMUTIL_XML_Node_t request,
                             SYSTEMUTIL_XML_Node_t response)
{
    DeleteSchedule(false, handle, request, response);
}

void UMS_SRSS_XNDSDeleteSchedule(struct ums_srsssm_action *handle,
                             SYSTEMUTIL_XML_Node_t request,
                             SYSTEMUTIL_XML_Node_t response)
{
    DeleteSchedule(true, handle, request, response);
}

void UMS_SRSS_DisableRecordTask(struct ums_srsssm_action *handle,
                                SYSTEMUTIL_XML_Node_t request,
                                SYSTEMUTIL_XML_Node_t response)
{
    const char action[] = "DisableRecordTask";
    const UMS_String ns;
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ACTION;
    uint32_t booking_id = 0u;
    struct ums_status_response *ssm_reply = NULL;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();
    uint32_t version;

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);
    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = GetRTBookingId(request, &booking_id);
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = HasRecordingCompleted(booking_id);

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            if (SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(response,
                                        U("u:DisableRecordTaskResponse"),
                                        U("xmlns:u"),
                                        ns,
                                        NULL)))
            {
                ssm_reply = UMS_SV_alloc(sizeof(*ssm_reply));
                if (ssm_reply == NULL)
                {
                    UMS_LOG_ERROR(("UMS_SV_alloc failed."));
                }
                else
                {
                    ssm_reply->bm_action = UMS_BM_ACTION_RECORD_ACTION;
                    ssm_reply->handle = handle;
                    ssm_reply->response = response;

                    if (bm_cbs->stop_and_save_cb(booking_id,
                                                 ssm_reply)
                                            == UMS_BM_STATUS_OK)
                    {
                        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                    }
                    else
                    {
                        UMS_LOG_ERROR(("Stop and save failed for %u", booking_id));
                        (void)UMS_SV_free(ssm_reply);
                    }
                }
            }
        }
    }

    /* if the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }
    }
}

void UMS_SRSS_EnableRecordTask(struct ums_srsssm_action *handle,
                               SYSTEMUTIL_XML_Node_t request,
                               SYSTEMUTIL_XML_Node_t response)
{
    const char action[] = "EnableRecordTask";
    const UMS_String ns;
    int32_t upnp_error_code;
    uint32_t booking_id = 0u;
    struct ums_status_response *ssm_reply = NULL;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();
    uint32_t version;

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);
    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = GetRTBookingId(request, &booking_id);
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = HasRecordingCompleted(booking_id);

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            if (SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(response,
                                        U("u:EnableRecordTaskResponse"),
                                        U("xmlns:u"),
                                        ns,
                                        NULL)))
            {
                ssm_reply = UMS_SV_alloc(sizeof(*ssm_reply));
                if (ssm_reply == NULL)
                {
                    UMS_LOG_ERROR(("UMS_SV_alloc failed."));
                }
                else
                {
                    ssm_reply->bm_action = UMS_BM_ACTION_RECORD_ACTION;
                    ssm_reply->handle = handle;
                    ssm_reply->response = response;

                    if (bm_cbs->resume_recording_cb(booking_id,
                                                    ssm_reply)
                                                == UMS_BM_STATUS_OK)
                    {
                        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                    }
                    else
                    {
                        UMS_LOG_ERROR(("Resume recording failed for %u", booking_id));
                        (void)UMS_SV_free(ssm_reply);
                    }
                }
            }
        }
    }

    /* if the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }
    }
}

void UMS_SRSS_XNDSUnlinkRecordTask(struct ums_srsssm_action *handle,
                                   SYSTEMUTIL_XML_Node_t request,
                                   SYSTEMUTIL_XML_Node_t response)
{
    const char action[] = "X_NDS_UnlinkRecordTask";
    const UMS_String ns;
    int32_t upnp_error_code;
    uint32_t booking_id = 0u;
    struct ums_status_response *ssm_reply = NULL;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();
    uint32_t version;

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);
    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (version < UNLINK_RT_VER_MIN)
        {
            UMS_LOG_WARN(("%s:%u version not supported",
                          action, version));
            upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ACTION;
        }
        else
        {
            upnp_error_code = GetRTBookingId(request, &booking_id);
        }
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        if (SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(response,
                                        U("u:X_NDS_UnlinkRecordTaskResponse"),
                                        U("xmlns:u"),
                                        ns,
                                        NULL)))
        {
            ssm_reply = UMS_SV_alloc(sizeof(*ssm_reply));
            if (ssm_reply == NULL)
            {
                UMS_LOG_ERROR(("UMS_SV_alloc failed."));
            }
            else
            {
                ssm_reply->bm_action = UMS_BM_ACTION_RECORD_ACTION;
                ssm_reply->handle = handle;
                ssm_reply->response = response;

                if (bm_cbs->unlink_booking_cb(booking_id,
                                              ssm_reply)
                                              == UMS_BM_STATUS_OK)
                {
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                }
                else
                {
                        UMS_LOG_ERROR(("Unlink booking failed for %u", booking_id));
                    (void)UMS_SV_free(ssm_reply);
                }
            }
        }
    }

    /* if the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }
    }
}

void UMS_SRSS_StatusResponse(const void *payload)
{
    struct ums_status_response *resp = (struct ums_status_response *)payload;

    UMS_DECLARE_FN();

    if (UMS_SRSS_SSM_SendResponse(resp->handle,
                                  resp->response,
                                  resp->upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }
}

void UMS_SRSS_BMActionComplete(uint32_t upnp_error_code,
                               void *priv)
{
    struct ums_status_response *response = priv;
    UMS_DECLARE_FN();

    if (response != NULL)
    {
        switch (response->bm_action)
        {
            case UMS_BM_ACTION_DELETE_SCHEDULE:
                ScheduleDeleted(upnp_error_code, priv);
                break;

            case UMS_BM_ACTION_RECORD_ACTION:
                RecordAction(upnp_error_code, priv);
                break;

            default:
                UMS_LOG_ERROR(("Unrecognised BM action %d", response->bm_action));
        }

        (void)UMS_SV_free(response);
    }
    else
    {
        UMS_LOG_ERROR(("NULL private data"));
    }
}

