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
#include <string.h>
#include <stdio.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemlocator.h"
#include "systemutil_xml.h"
#include "systemutil_xml_private.h"

#include "ssm_upnp.h"

#include "ustring.h"
#include "ums_utils.h"
#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_conv.h"
#include "ums_mem.h"
#include "ums_bit_array.h"
#include "ums_ixml.h"
#include "ums_dxml.h"
#include "ums_cfg.h"
#include "ums_prop_conv.h"
#include "ums_fmt.h"
#include "ums_format.h"
#include "ums_cds_srs.h"
#include "ums_cat.h"
#include "ums_av.h"

#include "ums.h"
#include "ums_srs.h"
#include "ums_srss.h"
#include "ums_srs_props.h"
#include "ums_srs_upnp_err.h"
#include "ums_srs_xml.h"
#include "ums_srs_priv.h"
#include "ums_srs_state.h"
#include "ums_srs_ssm.h"
#include "ums_srs_simple.h"
#include "ums_srs_browse_priv.h"
#include "ums_srs_browse.h"

/*****************
 * Local defines *
 *****************/

/** Maximum length of property name string */
#define MAX_PROP_NAME_LEN 80

/* Size of buffer needed to store max. size activePeriod which is
 * yyyy-mm-ddThh:mm:ssZ/yyyy-mm-ddThh:mm:ssZ.
 * UMS_FMT_STR_FORMATTED_DATE_TIME_STORAGE includes the null terminator so when
 * doubling, one of the null terminators will be replaced by '/'.
 */
#define ACTIVE_PERIOD_BUFF_LEN (UMS_FMT_STR_FORMATTED_DATE_TIME_STORAGE * 2)

/***************/
/* Local types */
/***************/

/** Maps a namespace to its set of supported properties */
struct ns_map
{
    const UMS_String ns_name;
    struct bit_array *properties;
};

/** Used to associate a property with its required @type property. e.g. if matchedID is
 *  added then matchedID@type must also be added. */
struct type_prop
{
    enum ums_srs_property property;
    enum ums_srs_property property_type;
};

/** Contains details of CDS locator used for scheduledCDSObjectID */
struct cds_locator
{
    enum UMS_CAT_SRS_Class srs_class;

    /* valid for UMS_CAT_SRS_CLASS_CDSNONEPG */
    bool is_review_buff;

    /* valid for UMS_CAT_SRS_CLASS_CDSNONEPG and UMS_CAT_SRS_CLASS_CDSEPG */
    SYSTEMLOCATOR_Handle locator;
};

/** Contains parameters retrieved from the Browse request. */
struct srs_browse_params
{
    struct bit_array *srs_props;
    struct bit_array *cds_props;
    uint32_t starting_index;
    uint32_t requested_count;
};

/** Contains bookings/signups identifiers retrieved during Browse request. */
struct srs_rec_ids
{
    UMS_CAT_LIST_HANDLE list;
    uint32_t num;
    uint32_t *ids;
    bool is_signup;
};

/** info to generate an SSM success/failure response */
struct ums_srs_status_response
{
    struct ums_srsssm_action *handle;
    SYSTEMUTIL_XML_Node_t response;
};


/*******************/
/* Local variables */
/*******************/

/** List of required SRS RecordTask properties as per the SRS spec. (excluding
 * @id which we always add) */
static const enum ums_srs_property f_required_rt_prop_ids[] =
{
    UMS_PROP_SRS_TITLE,
    UMS_PROP_SRS_CLASS,
    UMS_PROP_SRS_PRIORITY,
    UMS_PROP_SRS_REC_DST,
    UMS_PROP_SRS_REC_DST_MEDIA,
    UMS_PROP_SRS_REC_DST_PREF,
    UMS_PROP_SRS_RT_SCH_ID,
    UMS_PROP_SRS_RT_CHAN_ID,
    UMS_PROP_SRS_RT_CHAN_ID_TYPE,
    UMS_PROP_SRS_RT_START_TIME,
    UMS_PROP_SRS_RT_DURATION,
    UMS_PROP_SRS_RT_REC_QUALITY,
    UMS_PROP_SRS_RT_REC_QUALITY_TYPE,
    UMS_PROP_SRS_RT_STATE,
    UMS_PROP_SRS_RT_PHASE,
    UMS_PROP_SRS_RT_RECORDING,
    UMS_PROP_SRS_RT_BITS_RECD,
    UMS_PROP_SRS_RT_BITS_MISS,
    UMS_PROP_SRS_RT_FTL_ERR,
    UMS_PROP_SRS_RT_CURR_ERRORS,
    UMS_PROP_SRS_RT_ERR_HIST,
    UMS_PROP_SRS_RT_PENDING_ERR,
    UMS_PROP_SRS_RT_INFO_LIST
};

/** List of required SRS RecordSchedule properties as per the SRS spec. (excluding
 * @id which we always add). This includes the required properties for ALL the
 * classes. Properties not relevant for a particular class will be filtered out
 * when adding properties to the response. */
static const enum ums_srs_property f_required_rs_prop_ids[] =
{
    UMS_PROP_SRS_TITLE,
    UMS_PROP_SRS_CLASS,
    UMS_PROP_SRS_PRIORITY,
    UMS_PROP_SRS_REC_DST,
    UMS_PROP_SRS_REC_DST_MEDIA,
    UMS_PROP_SRS_REC_DST_PREF,
    UMS_PROP_SRS_SCH_STATE,
    UMS_PROP_SRS_CURR_ERRORS,
    UMS_PROP_SRS_ABNORMAL_TASKS,
    UMS_PROP_SRS_RS_TASK_COUNT,
    UMS_PROP_SRS_CDS_ID,
    UMS_PROP_SRS_START_TIME,
    UMS_PROP_SRS_DURATION,
    UMS_PROP_SRS_PROG_CODE,
    UMS_PROP_SRS_PROG_CODE_TYPE,
    UMS_PROP_SRS_MATCHING_ID,
    UMS_PROP_SRS_MATCHING_ID_TYPE
};

/* srs:scheduleState strings indexed by enum UMS_CAT_SRS_ScheduleState */
static const uint8_t *f_schedule_state_str[UMS_CAT_SRS_SCH_STATE_LASTVALUE] =
{
    U(""),
    U("OPERATIONAL"),
    U("COMPLETED"),
    U("ERROR")
};

/** Number of RecordTask supported namespaces */
static uint32_t f_num_rt_ns;

/** Number of RecordSchedule supported namespaces */
static uint32_t f_num_rs_ns;

/** true if browse module has been initialised */
static bool f_srss_browse_init = false;

/** Maps namespace to its set of RecordTask properties */
static struct ns_map *f_rt_ns_map;

/** Maps namespace to its set of RecordSchedule properties */
static struct ns_map *f_rs_ns_map;

/** Bit array of all supported (i.e. required and optional) SRS RecordTask properties */
static struct bit_array *f_all_rt_srs_props = NULL;

/** Bit array of all supported (i.e. required and optional) SRS RecordSchedule properties */
static struct bit_array *f_all_rs_srs_props = NULL;

/** Bit array of all supported CDS RecordTask properties */
static struct bit_array *f_all_rt_cds_props = NULL;

/** Bit array of all supported CDS RecordTask properties */
static struct bit_array *f_all_rs_cds_props = NULL;

/** Bit array of required i.e. mandatory RecordTask properties */
static struct bit_array *f_required_rt_props = NULL;

/** Bit array of required i.e. mandatory RecordSchedule properties */
static struct bit_array *f_required_rs_props = NULL;

static uint8_t *f_cds_item_buf = NULL;

/** Values for various type attributes. */
static const UMS_String f_priority_type = U("PREDEF");
static const UMS_String f_quality_type = U("DEFAULT");
static const UMS_String f_loc_type;
static const UMS_String f_prog_code_type;
static const UMS_String f_series_type;
static const UMS_String f_push_type;

/** Defines properties which have a corresponding @type property */
static struct type_prop f_prop_type_map[] =
{
    {UMS_PROP_SRS_DES_PRIORITY, UMS_PROP_SRS_DES_PRIORITY_TYPE},
    {UMS_PROP_SRS_DES_QUALITY, UMS_PROP_SRS_DES_QUALITY_TYPE},
    {UMS_PROP_SRS_PROG_CODE, UMS_PROP_SRS_PROG_CODE_TYPE},
    {UMS_PROP_SRS_MATCHING_ID, UMS_PROP_SRS_MATCHING_ID_TYPE},
    {UMS_PROP_SRS_RT_CHAN_ID, UMS_PROP_SRS_RT_CHAN_ID_TYPE},
    {UMS_PROP_SRS_RT_PROG_CODE, UMS_PROP_SRS_RT_PROG_CODE_TYPE},
    {UMS_PROP_SRS_RT_REC_QUALITY, UMS_PROP_SRS_RT_REC_QUALITY_TYPE},
    {UMS_PROP_SRS_RT_MATCHED_ID, UMS_PROP_SRS_RT_MATCHED_ID_TYPE}
};

/*******************/
/* Local functions */
/*******************/

/** Returns the appropriate all SRS props bit array.
 *
 *  @param[in] is_record_task - true for recordTask, false for recordSchedule.
 *
 *  @return appropriate all SRS props bit array.
 */
static struct bit_array *GetAllSrsPropsBitArr(bool is_record_task)
{
    struct bit_array *props;

    if (is_record_task == true)
    {
        props = f_all_rt_srs_props;
    }
    else
    {
        props = f_all_rs_srs_props;
    }

    return props;
}

/** Returns the appropriate all CDS props bit array.
 *
 *  @param[in] is_record_task - true for recordTask, false for recordSchedule.
 *
 *  @return appropriate all CDS props bit array.
 */
static struct bit_array *GetAllCDSPropsBitArr(bool is_record_task)
{
    struct bit_array *props;

    if (is_record_task == true)
    {
        props = f_all_rt_cds_props;
    }
    else
    {
        props = f_all_rs_cds_props;
    }

    return props;
}

/** Returns the appropriate required SRS props bit array.
 *
 *  @param[in] is_record_task - true for recordTask, false for recordSchedule.
 *
 *  @return appropriate required SRS props bit array.
 */
static struct bit_array *GetReqSrsPropsBitArr(bool is_record_task)
{
    struct bit_array *props;

    if (is_record_task == true)
    {
        props = f_required_rt_props;
    }
    else
    {
        props = f_required_rs_props;
    }

    return props;
}

/** Returns the equivalent SRS class string.
 *
 *  @param[in] srs_class - SRS class.
 *
 *  @return Equivalent SRS class string or NULL if \p srs_class is not valid.
 */
static const UMS_String GetSrsClassStr(enum UMS_CAT_SRS_Class srs_class)
{
    const UMS_String class_str = NULL;
    UMS_DECLARE_FN();

    switch (srs_class)
    {
        case UMS_CAT_SRS_CLASS_CDSEPG:
            class_str = SRS_CDSEPG_CLASS_STR;
            break;

        case UMS_CAT_SRS_CLASS_CDSNONEPG:
            class_str = SRS_CDSNONEPG_CLASS_STR;
            break;

        case UMS_CAT_SRS_CLASS_CONTENTID:
            class_str = SRS_CONTENTID_CLASS_STR;
            break;

        case UMS_CAT_SRS_CLASS_PROGRAMCODE:
            class_str = SRS_PROGRAMCODE_CLASS_STR;
            break;

        default:
            UMS_LOG_ERROR(("Unknown class %d", srs_class));
            break;
    }

    return class_str;
}

/** Returns the equivalent srs:activePeriod string.
 *
 *  @note This function is not thread safe and the caller does not have to free
 *        the returned string.
 *
 *  @param[in] rec_limits - contains start and end times of period.
 *
 *  @return Equivalent srs:activePeriod string or NULL if error.
 */
static const UMS_String GetActivePeriodStr(const struct UMS_BM_RecLimits *rec_limits)
{
    static uint8_t active_period_buff[ACTIVE_PERIOD_BUFF_LEN];
    UMS_String active_period_str = active_period_buff;
    UMS_DECLARE_FN();

    active_period_str[0] = 0u;

    if (rec_limits->active_period_start == 0u)
    {
        (void)ustrcat(active_period_str, "NOW");
    }
    else
    {
        if (UMS_FormatUtcTime(rec_limits->active_period_start,
                              active_period_str) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to format active_period_start"));
            active_period_str = NULL;
        }
    }

    if (active_period_str != NULL)
    {
        (void)ustrcat(active_period_str, "/");

        if (rec_limits->active_period_end == 0u)
        {
            (void)ustrcat(active_period_str, "INFINITY");
        }
        else
        {
            size_t start_str_len = ustrlen(active_period_str);

            if (UMS_FormatUtcTime(rec_limits->active_period_end,
                                  (active_period_str + start_str_len)) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to format active_period_end"));
                active_period_str = NULL;
            }
        }
    }

    return active_period_str;
}

/** Returns the equivalent srs:additionalStatusInfo string.
 *
 *  @param[in] task_err - task error e.g. conflict or PPV.
 *
 *  @return Equivalent srs:additionalStatusInfo string or NULL if error.
 */
static const UMS_String GetAdditionalStatusInfoStr(enum UMS_CAT_TASK_ERR task_err)
{
    const UMS_String add_status_info = NULL;
    UMS_DECLARE_FN();

    /* additionalStatusInfo gives reason for abnormalTasksExist */
    switch (task_err)
    {
        case UMS_CAT_TASK_ERR_UNDEF:
            /* "0" = no error */
            add_status_info = U("0");
            break;

        case UMS_CAT_TASK_ERR_CNF_TUNER:
        case UMS_CAT_TASK_ERR_CNF_DISK_QUOTA:
        case UMS_CAT_TASK_ERR_CNF_RB_DISK_QUOTA:
            /* "1" = conflict */
            add_status_info = U("1");
            break;

        case UMS_CAT_TASK_ERR_PPV:
            /* "2" = purchase required */
            add_status_info = U("2");
            break;

        default:
            UMS_LOG_ERROR(("Unrecognised task error %u", task_err));
            break;
    }

    return add_status_info;
}

/** Returns the equivalent srs:scheduleState@currentErrors string.
 *
 *  @param[in] task_err - task error e.g. conflict or PPV.
 *
 *  @return Equivalent srs:scheduleState@currentErrors string.
 */
static const UMS_String GetRSCurrentErrorsStr(enum UMS_CAT_TASK_ERR task_err)
{
    const UMS_String curr_errors = NULL;
    UMS_DECLARE_FN();

    switch (task_err)
    {
        case UMS_CAT_TASK_ERR_UNDEF:
            /* General error */
            curr_errors = U("100");
            break;

        case UMS_CAT_TASK_ERR_CNF_TUNER:
        case UMS_CAT_TASK_ERR_CNF_DISK_QUOTA:
        case UMS_CAT_TASK_ERR_CNF_RB_DISK_QUOTA:
        case UMS_CAT_TASK_ERR_PPV:
            /* General resource error (conflict or PPV scenario) */
            curr_errors = U("105");
            break;

        default:
            UMS_LOG_ERROR(("Unknown task_err %d", task_err));
            break;
    }

    return curr_errors;
}

/** Returns the equivalent srs:taskState@currentErrors string.
 *
 *  @param[in] task_err - task error e.g. conflict or PPV.
 *
 *  @return Equivalent srs:taskState@currentErrors string.
 */
static const UMS_String GetRTCurrentErrorsStr(enum UMS_CAT_TASK_ERR task_err)
{
    const UMS_String curr_err = NULL;
    UMS_DECLARE_FN();

    switch (task_err)
    {
        case UMS_CAT_TASK_ERR_CNF_TUNER:
            /* tuner conflict - conflicting program loser */
            curr_err = U("401");
            break;

        case UMS_CAT_TASK_ERR_CNF_DISK_QUOTA:
            /* disk quota conflict - media low space */
            curr_err = U("204");
            break;

        case UMS_CAT_TASK_ERR_CNF_RB_DISK_QUOTA:
            /* review buffer disk quota conflict - vendor defined error */
            curr_err = U("250");
            break;

        case UMS_CAT_TASK_ERR_PPV:
            /* purchase required - vendor defined error */
            curr_err = U("251");
            break;

        default:
            UMS_LOG_ERROR(("Unknown task_err %d", task_err));
            break;
    }

    return curr_err;
}

/** This returns a CDS object ID suitable for insertion into a scheduledCDSObjectID
 *  property for a recordSchedule. The CDS object id prefix depends on the class
 *  i.e. for CDSEPG the locator refers to the EPG container and for CDSNONEPG
 *  the locator refers to the services container or review buffer container. This
 *  property is not valid for any other class so NULL will be returned in that case.
 *
 *  @param[in] cds_locator - CDS locator info.
 *  @return CDS object id or NULL if prefix not configured or class is not appropriate.
 */
static const UMS_String GetCdsObjIdFromLoc(const struct cds_locator *cds_locator)
{
    /* make this static as UMS_CDS_OBJ_ID_MAX_BUFSIZE has a dependency on a project
     * define and so outside our control and therefore we want to avoid any large
     * declarations on the stack. */
    static uint8_t cds_obj_id[UMS_BOUND_CDS_OBJ_ID_MAX_BUFSIZE];
    const UMS_String cds_obj_id_str = NULL;
    const UMS_String prefix = U("");
    size_t prefix_len = 0u;
    UMS_DECLARE_FN();

    if (cds_locator->srs_class == UMS_CAT_SRS_CLASS_CDSEPG)
    {
        UMS_SRSS_GetEpgCDSPrefix(&prefix, &prefix_len);

        if (prefix_len == 0u)
        {
            UMS_LOG_WARN(("EPG CDS prefix not configured "));
        }
    }
    else
    {
        if (cds_locator->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
        {
            if (cds_locator->is_review_buff == false)
            {
                UMS_SRSS_GetServicesCDSPrefix(&prefix, &prefix_len);

                if (prefix_len == 0u)
                {
                    UMS_LOG_WARN(("Services CDS prefix not configured "));
                }
            }
            else
            {
                UMS_SRSS_GetReviewBuffCDSPrefix(&prefix, &prefix_len);

                if (prefix_len == 0u)
                {
                    UMS_LOG_WARN(("Review buff CDS prefix not configured "));
                }
            }
        }
    }

    if (prefix_len != 0u)
    {
        UMS_String loc_str = UMS_FormatLocator(cds_locator->locator);

        if (loc_str != NULL)
        {
            if (UMS_CDSS_CreateObjectId(cds_obj_id,
                                        sizeof(cds_obj_id),
                                        prefix,
                                        loc_str) == UMS_STATUS_OK)
            {
                cds_obj_id_str = cds_obj_id;
            }
            else
            {
                UMS_LOG_ERROR(("UMS_CDSS_CreateObjectId failed"));
            }
            (void)UMS_SV_free(loc_str);
        }
        else
        {
            UMS_LOG_ERROR(("UMS_FormatLocator failed"));
        }
    }

    return cds_obj_id_str;
}

/** Maps booking state to recordSchedule scheduleState and abnormalTasksExist.
 *
 *  @param[in] booking - booking to map.
 *  @param[out] schState - corresponding scheduleState.
 *  @param[out] abnormal_tasks_exist - corresponding abnormalTasksExist.
 *  @retval UMS_STATUS_OK - successfully mapped state.
 *  @retval UMS_STATUS_FAILED - failed to map state.
 */
static SYSTEM_STATUS MapBookingStateToSchState(const struct UMS_CAT_Booking_Info *booking,
                                               enum UMS_CAT_SRS_ScheduleState *schState,
                                               uint32_t *abnormal_tasks_exist)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    UMS_DECLARE_FN();

    switch (booking->booking_state.state)
    {
        case UMS_CAT_ST_IDLE_READY:
        case UMS_CAT_ST_ACT_TRANS_FROMST:
        case UMS_CAT_ST_ACT_REC_FROMST_OK:
            *schState = UMS_CAT_SRS_SCH_STATE_OPER;
            *abnormal_tasks_exist = 0u;
            break;

        case UMS_CAT_ST_DONE_FULL:
            *schState = UMS_CAT_SRS_SCH_STATE_COMP;
            *abnormal_tasks_exist = 0u;
            break;

        case UMS_CAT_ST_DONE_PARTIAL:
        case UMS_CAT_ST_DONE_EMPTY:
            *schState = UMS_CAT_SRS_SCH_STATE_COMP;
            *abnormal_tasks_exist = 1u;
            break;

        case UMS_CAT_ST_IDLE_ATRISK:
        case UMS_CAT_ST_ACT_TRANS_RESTRT:
        case UMS_CAT_ST_ACT_REC_FROMST_ATRSK:
        case UMS_CAT_ST_ACT_REC_RESTRT_OK:
        case UMS_CAT_ST_ACT_REC_RESTRT_ATRSK:
        case UMS_CAT_ST_ACT_NOTRECORDING:
            *schState = UMS_CAT_SRS_SCH_STATE_ERROR;
            *abnormal_tasks_exist = 1u;
            break;

        default:
            UMS_LOG_ERROR(("Unrecognised booking state %u",
                           booking->booking_state.state));
            ret_status = UMS_STATUS_FAILED;
            break;
    }

    return ret_status;
}

/** Add CDS properties (from a schedule object) to <item> in SRS document.
 *
 * @param[in] item - SRS item to add the CDS properties to.
 *
 * @param[in] locator - channel or event locator.
 *
 * @param[in] cds_obj_id_prefix - CDS object id prefix.
 *
 * @retval #UMS_STATUS_OK - CDS properties appended.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
static SYSTEM_STATUS AddSchedCDSProps(SYSTEMUTIL_XML_Element_t item,
                                      SYSTEMLOCATOR_Handle locator,
                                      const UMS_String cds_obj_id_prefix)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    UMS_String loc_str;
    UMS_DECLARE_FN();

    loc_str = UMS_FormatLocator(locator);

    if (loc_str != NULL)
    {
        uint8_t cds_obj_id[UMS_BOUND_CDS_OBJ_ID_MAX_BUFSIZE];

        if (UMS_CDSS_CreateObjectId(cds_obj_id, sizeof(cds_obj_id),
                                    cds_obj_id_prefix, loc_str) == UMS_STATUS_OK)
        {
            ret_status = UMS_SRSS_XML_AddCDSRefProps(item,
                                                     NULL,
                                                     cds_obj_id,
                                                     U("scheduledCDSObjectID"),
                                                     U("schObj001"));
        }
        else
        {
            UMS_LOG_ERROR(("UMS_CDSS_CreateObjectId failed"));
        }
        (void)UMS_SV_free(loc_str);
    }

    return ret_status;
}

/** Adds properties that are common for the four supported RecordSchedule classes.
 *
 * This function adds the <item> element and then adds the common properties to it.
 * If there are any failures, then the caller will be responsible for destroying
 * srs_doc.
 *
 * @param[in] srs_doc - SRS doc to add to.
 *
 * @param[in] params - RecordSchedule params needed to determine property values.
 *
 * @param[out] srs_item - <item> element added to srs doc.
 *
 * @retval #UMS_STATUS_OK - properties appended.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
static SYSTEM_STATUS AddCommonRecSchProps(SYSTEMUTIL_XML_Document_t srs_doc,
                                          const struct srs_rec_sched_params *params,
                                          SYSTEMUTIL_XML_Element_t *srs_item)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    const UMS_String class_name = NULL;
    SYSTEMUTIL_XML_Element_t item;
    const UMS_String curr_errors = U("");
    UMS_DECLARE_FN();

    ret_status = UMS_SRSS_XML_AddBooking(srs_doc,
                                         (UMS_String)params->srs_obj_id,
                                         &item);

    if (ret_status == UMS_STATUS_OK)
    {
        class_name = GetSrsClassStr(params->class_name);

        if (class_name == NULL)
        {
            ret_status = UMS_STATUS_FAILED;
        }

        if (ret_status == UMS_STATUS_OK)
        {
            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_CLASS,
                                                       class_name);
        }

        if (ret_status == UMS_STATUS_OK)
        {
            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_TITLE,
                                                       params->title);
        }

        if (ret_status == UMS_STATUS_OK)
        {
            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_PRIORITY,
                                                       U("L1"));
        }

        if (ret_status == UMS_STATUS_OK)
        {
            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_DES_PRIORITY,
                                                       U("DEFAULT"));
        }

        if (ret_status == UMS_STATUS_OK)
        {
            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_DES_PRIORITY_TYPE,
                                                       f_priority_type);
        }

        if (ret_status == UMS_STATUS_OK)
        {
            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_REC_DST,
                                                       params->recording_storage_unit);

            if (ret_status == UMS_STATUS_OK)
            {
                ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                      UMS_PROP_SRS_REC_DST_MEDIA,
                                                      params->recording_media_type);
            }

            if (ret_status == UMS_STATUS_OK)
            {
                ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                      UMS_PROP_SRS_REC_DST_PREF,
                                                      U("1"));
            }
        }

        if (ret_status == UMS_STATUS_OK)
        {
            const UMS_String des_rec_quality = U("AUTO");

            if (NULL != params->desired_rec_quality)
            {
                des_rec_quality = params->desired_rec_quality;
            }

            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_DES_QUALITY,
                                                       des_rec_quality);
        }

        if (ret_status == UMS_STATUS_OK)
        {
            const UMS_String des_rec_quality_type = U("DEFAULT");

            if (NULL != params->desired_rec_quality)
            {
                des_rec_quality_type = f_quality_type;
            }
            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_DES_QUALITY_TYPE,
                                                       des_rec_quality_type);
        }

        if (ret_status == UMS_STATUS_OK)
        {
            const UMS_String rec_sch_state = U("");

            switch (params->scheduleState)
            {
                case UMS_CAT_SRS_SCH_STATE_OPER:
                    rec_sch_state = U("OPERATIONAL");
                    break;

                case UMS_CAT_SRS_SCH_STATE_COMP:
                    rec_sch_state = U("COMPLETED");
                    break;

                case UMS_CAT_SRS_SCH_STATE_ERROR:
                    rec_sch_state = U("ERROR");
                    curr_errors = GetRSCurrentErrorsStr(params->task_err);
                    if (curr_errors == NULL)
                    {
                        UMS_LOG_ERROR(("GetRSCurrentErrorsStr failed"));
                        ret_status = UMS_STATUS_FAILED;
                    }
                    break;

                default:
                    ret_status = UMS_STATUS_FAILED;
                    UMS_LOG_ERROR(("%u is not a valid recSched state",
                                   params->scheduleState));
                    break;
            }

            if (ret_status == UMS_STATUS_OK)
            {
                ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                           UMS_PROP_SRS_SCH_STATE,
                                                           rec_sch_state);
            }
        }

        if (ret_status == UMS_STATUS_OK)
        {
            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_CURR_ERRORS,
                                                       curr_errors);
        }

        if (ret_status == UMS_STATUS_OK)
        {
            const UMS_String abnormal_tasks = U("0");

            if (params->abnormal_tasks_exist == true)
            {
                const UMS_String add_status_info;

                abnormal_tasks = U("1");

                /* additionalStatusInfo gives reason for abnormal tasks */
                add_status_info = GetAdditionalStatusInfoStr(params->task_err);

                if (add_status_info != NULL)
                {
                    ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                               UMS_PROP_SRS_ADD_STATUS_INFO,
                                                               add_status_info);
                }
                else
                {
                    UMS_LOG_ERROR(("GetAdditionalStatusInfoStr failed : %u",
                                    params->task_err));
                    ret_status = UMS_STATUS_FAILED;
                }
            }

            if (ret_status == UMS_STATUS_OK)
            {
                ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                           UMS_PROP_SRS_ABNORMAL_TASKS,
                                                           abnormal_tasks);
            }
        }

        if (ret_status == UMS_STATUS_OK)
        {
            uint8_t task_count[STR_FORMATTED_UINT_STORAGE];

            UMS_FormatUint32(params->task_count, task_count);

            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       UMS_PROP_SRS_RS_TASK_COUNT,
                                                       task_count);
        }

        if (ret_status == UMS_STATUS_OK)
        {
            *srs_item = item;
        }
    }

    if (ret_status != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to add properties to SRS doc"));
    }

    return ret_status;
}

/** Get the RT phase string.
 *
 *  @param[in] rt_state - recordTask state.
 *  @return recordTask phase string, NULL if state not recognised.
 */
static const UMS_String GetRTPhaseStr(enum UMS_CAT_State rt_state)
{
    const UMS_String phase;

    switch (rt_state)
    {
        case UMS_CAT_ST_IDLE_READY:
        case UMS_CAT_ST_IDLE_ATRISK:
            phase = U("IDLE");
            break;

        case UMS_CAT_ST_ACT_TRANS_FROMST:
        case UMS_CAT_ST_ACT_TRANS_RESTRT:
        case UMS_CAT_ST_ACT_REC_FROMST_OK:
        case UMS_CAT_ST_ACT_REC_FROMST_ATRSK:
        case UMS_CAT_ST_ACT_REC_RESTRT_OK:
        case UMS_CAT_ST_ACT_REC_RESTRT_ATRSK:
        case UMS_CAT_ST_ACT_NOTRECORDING:
            phase = U("ACTIVE");
            break;

        case UMS_CAT_ST_DONE_FULL:
        case UMS_CAT_ST_DONE_PARTIAL:
        case UMS_CAT_ST_DONE_EMPTY:
            phase = U("DONE");
            break;

        default:
            phase = NULL;
    }

    return phase;
}

/** Get the RT state string.
 *
 *  @param[in] rt_state - recordTask state.
 *  @return recordTask phase string, NULL if state not recognised.
 */
static const UMS_String GetRTStateStr(enum UMS_CAT_State rt_state)
{
    /* indexed by enum UMS_CAT_State */
    static const UMS_String state[] =
    {
        NULL,
        U("IDLE.READY"),
        U("IDLE.ATRISK"),
        U("ACTIVE.TRANSITION_FROMSTART"),
        U("ACTIVE.TRANSITION_RESTART"),
        U("ACTIVE.RECORDING_FROMSTART_OK"),
        U("ACTIVE.RECORDING_FROMSTART_ATRISK"),
        U("ACTIVE.RECORDING_RESTART_OK"),
        U("ACTIVE.RECORDING_RESTART_ATRISK"),
        U("ACTIVE.NOTRECORDING"),
        U("DONE.FULL"),
        U("DONE.PARTIAL"),
        U("DONE.EMPTY"),
    };

    const UMS_String state_str = NULL;

    if ((rt_state > UMS_CAT_ST_UNDEF) && (rt_state < UMS_CAT_ST_LASTVALUE))
    {
        state_str = state[rt_state];
    }

    return state_str;
}

/** Returns info from the Catalogue about the recordSchedule.
 *  \p booking or \p signup must be freed after use.
 *
 *  @param[in] list - bookings or signups list.
 *  @param[in] record_id - booking or signup id.
 *  @param[in] is_signup - true if \p record_id refers to signup.
 *                         false if \p record_id refers to booking.
 *  @param[out] booking - booking info if \p is_signup is false.
 *  @param[out] signup - signup info if \p is_signup is true.
 *  @param[out] cds_locator - CDS locator info.
 *  @return UPnP error code.
 */
static int32_t GetRecSchedInfo(UMS_CAT_LIST_HANDLE list,
                               uint32_t record_id,
                               bool is_signup,
                               struct UMS_CAT_Booking_Info *booking,
                               struct UMS_CAT_Signup_Info *signup,
                               struct cds_locator *cds_locator)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEM_STATUS status;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    UMS_DECLARE_FN();

    if (is_signup == true)
    {
        status = cat_cbs->get_signup_info_cb(list, record_id, signup);

        if (status == UMS_CAT_STATUS_SIGNUP_NOT_FOUND)
        {
            UMS_LOG_WARN(("Get signup info - signup not found for %u", record_id));
            upnp_error_code = SRS_E_INVALID_RS;
        }
        else
        {
            if (status == UMS_CAT_STATUS_OK)
            {
                cds_locator->srs_class = signup->srs_class;

                /* Later on when we add scheduledCDSObjectID we need to have the
                 * appropriate locator so that we can construct the CDS object ID.
                 * Signups can be created either by converting a booking to a
                 * signup by supplying a series id (query.contentID) or by a
                 * recurring manual booking (cdsNonEPG). Only cdsNonEPG refers to
                 * CDS so .... */
                if (signup->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
                {
                    struct UMS_CAT_SignupCdsNonEpg *cds_non_epg = & signup->u.cds_non_epg;

                    /* we must have a valid locator as scheduledCDSObjectID is
                     * mandatory */
                    if ( cds_non_epg->channel != SYSTEMLOCATOR_NULL_HANDLE)
                    {
                        if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Clone(cds_non_epg->channel,
                                                                      &cds_locator->locator)))
                        {
                            UMS_LOG_ERROR(("Failed to clone locator"));
                            status = UMS_CAT_STATUS_FAILED;
                        }
                    }
                    else
                    {
                        status = UMS_CAT_STATUS_FAILED;
                        UMS_LOG_ERROR(("Null locator for signup->channel"));
                    }
                }
                else
                {
                    cds_locator->locator = SYSTEMLOCATOR_NULL_HANDLE;
                }

                if (status != UMS_CAT_STATUS_OK)
                {
                    if (cat_cbs->free_signup_info_cb(signup) != UMS_CAT_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Free signup info failed for %u", record_id));
                    }
                }
            }
            else
            {
                UMS_LOG_ERROR(("Get signup info failed for signup %u", record_id));
            }
        }
    }
    else
    {
        status = cat_cbs->get_booking_info_cb(list, record_id, booking);

        if (status == UMS_CAT_STATUS_BOOKING_NOT_FOUND)
        {
            UMS_LOG_WARN(("Get booking info - booking not found for %u", record_id));
            upnp_error_code = SRS_E_INVALID_RS;
        }
        else
        {
            if (status == UMS_CAT_STATUS_OK)
            {
                cds_locator->srs_class = booking->srs_class;

                /* Later on when add scheduledCDSObjectID we need to have the
                 * appropriate locator so that we can construct the CDS object ID.
                 * Bookings that refer to CDS can only be created via cdsEPG and
                 * cdsNonEPG classes so ... */
                if (booking->srs_class == UMS_CAT_SRS_CLASS_CDSEPG)
                {
                    /* we must have a valid locator as scheduledCDSObjectID is
                     * mandatory */
                    if ( booking->u.cds_epg.event != SYSTEMLOCATOR_NULL_HANDLE)
                    {
                        if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Clone(booking->u.cds_epg.event,
                                                                     &cds_locator->locator)))
                        {
                            UMS_LOG_ERROR(("Failed to clone locator"));
                            status = UMS_CAT_STATUS_FAILED;
                        }
                    }
                    else
                    {
                        status = UMS_CAT_STATUS_FAILED;
                        UMS_LOG_ERROR(("Null locator for booking->u.cds_epg.event"));
                    }
                }
                else if (booking->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
                {
                    /* this is either a review buffer or manual booking */
                    if (booking->u.cds_non_epg.review_buff_loc == SYSTEMLOCATOR_NULL_HANDLE)
                    {
                        cds_locator->is_review_buff = false;

                        /* we must have a valid locator as scheduledCDSObjectID is
                         * mandatory */
                        if ( booking->channel != SYSTEMLOCATOR_NULL_HANDLE)
                        {
                            if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Clone(booking->channel,
                                                                         &cds_locator->locator)))
                            {
                                UMS_LOG_ERROR(("Failed to clone locator"));
                                status = UMS_CAT_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            status = UMS_CAT_STATUS_FAILED;
                            UMS_LOG_ERROR(("Null locator for booking->channel"));
                        }
                    }
                    else
                    {
                        cds_locator->is_review_buff = true;

                        if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Clone(booking->u.cds_non_epg.review_buff_loc,
                                                                     &cds_locator->locator)))
                        {
                            UMS_LOG_ERROR(("Failed to clone locator"));
                            status = UMS_CAT_STATUS_FAILED;
                        }
                    }
                }
                else
                {
                    /* This SRS class doesn't reference CDS */
                    cds_locator->locator = SYSTEMLOCATOR_NULL_HANDLE;
                }

                if (status != UMS_CAT_STATUS_OK)
                {
                    if (cat_cbs->free_booking_info_cb(booking) != UMS_CAT_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Free booking info failed for %u", record_id));
                    }
                }
            }
            else
            {
                UMS_LOG_ERROR(("Get booking info failed for booking %u", record_id));
            }
        }
    }

    if (status == UMS_CAT_STATUS_OK)
    {
        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    return upnp_error_code;
}


/** Adds a RecordTask string property.
 *
 * @param[in] item - <item> element in SRS doc to add property to.
 *
 * @param[in] prop - property to add.
 *
 * @param[in] booking_id - booking id of RecordTask.
 *
 * @param[in] booking - details of booking.
 *
 * @param[in] srs_state - details of task state.
 *
 * @retval #UMS_STATUS_OK - property appended.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
static SYSTEM_STATUS AddRTStringProp(SYSTEMUTIL_XML_Element_t item,
                                     enum  ums_srs_property prop,
                                     uint32_t booking_id,
                                     const struct UMS_CAT_Booking_Info *booking)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    char srs_obj_id[UMS_SRS_OBJ_ID_BUFF_LEN];
    char matched_id[STR_FORMATTED_UINT_STORAGE];
    const UMS_String ums_str = NULL;
    UMS_DECLARE_FN();

    switch (prop)
    {
        case UMS_PROP_SRS_TITLE:
            ums_str = booking->title;
            if (ums_str == NULL)
            {
                UMS_LOG_ERROR(("Missing title"));
                ret_status = UMS_STATUS_FAILED;
            }
            break;

        case UMS_PROP_SRS_CLASS:
            ums_str = U("OBJECT.RECORDTASK");
            break;

        case UMS_PROP_SRS_PRIORITY:
            ums_str = U("L1");
            break;

        case UMS_PROP_SRS_DES_PRIORITY:
            ums_str = U("DEFAULT");
            break;

        case UMS_PROP_SRS_DES_PRIORITY_TYPE:
            ums_str = f_priority_type;
            break;

        case UMS_PROP_SRS_REC_DST:
            ums_str = booking->recording_storage_unit;
            break;

        case UMS_PROP_SRS_REC_DST_MEDIA:
            ums_str = booking->recording_media_type;
            break;

        case UMS_PROP_SRS_REC_DST_PREF:
            ums_str = U("1");
            break;

        case UMS_PROP_SRS_DES_QUALITY:
        {
            if (NULL != booking->desired_rec_quality)
            {
                ums_str = booking->desired_rec_quality;
            }
            else
            {
            ums_str = U("AUTO");
            }
        }
            break;

        case UMS_PROP_SRS_DES_QUALITY_TYPE:
        {
            if (NULL != booking->desired_rec_quality)
            {
                ums_str = f_quality_type;
            }
            else
            {
                ums_str = U("DEFAULT");
            }
        }

        break;

        case UMS_PROP_SRS_RT_SCH_ID:
        {
            uint32_t record_id;
            uint32_t signup_id = UMS_CAT_UNDEFINED_SIGNUP_ID;
            bool is_signup = false;

            if (booking->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
            {
                signup_id = booking->u.cds_non_epg.signup_id;
            }
            else if (booking->srs_class == UMS_CAT_SRS_CLASS_CONTENTID)
            {
                signup_id = booking->u.content_id.signup_id;
            }
            else
            {
                if (booking->srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
                {
                    signup_id = booking->u.program_code.signup_id;
                }
            }

            if (signup_id == UMS_CAT_UNDEFINED_SIGNUP_ID)
            {
                record_id = booking_id;
            }
            else
            {
                is_signup = true;
                record_id = signup_id;
            }

            if (UMS_SRSS_GetRecordScheduleID(record_id,
                                             is_signup,
                                             srs_obj_id,
                                             sizeof(srs_obj_id)) == UMS_STATUS_OK)
            {
                ums_str = (UMS_String)srs_obj_id;
            }
            else
            {
                ret_status = UMS_STATUS_FAILED;
            }
            break;
        }

        case UMS_PROP_SRS_RT_REC_QUALITY:
            if (booking->is_hd)
            {
                ums_str = U("HD");
            }
            else
            {
                ums_str = U("SD");
            }
            break;

        case UMS_PROP_SRS_RT_REC_QUALITY_TYPE:
            {
                if (NULL != booking->desired_rec_quality)
                {
                    ums_str = f_quality_type;
                }
                else
                {
                    ums_str = U("DEFAULT");
                }
            }
            break;

        case UMS_PROP_SRS_RT_MATCHED_ID:
            if (booking->srs_class == UMS_CAT_SRS_CLASS_CONTENTID)
            {
                (void)snprintf(matched_id, sizeof(matched_id),
                           "%u", booking->u.content_id.id);
                ums_str = (UMS_String)matched_id;
            }
            break;

        case UMS_PROP_SRS_RT_MATCHED_ID_TYPE:
            if (booking->srs_class == UMS_CAT_SRS_CLASS_CONTENTID)
            {
                if (booking->u.content_id.type == UMS_CAT_CT_SERIES)
                {
                    ums_str = f_series_type;
                }
                else if (booking->u.content_id.type == UMS_CAT_CT_PUSH)
                {
                    ums_str = f_push_type;
                }
                else
                {
                    UMS_LOG_ERROR(("Unrecognised content id type : %d",
                                   booking->u.content_id.type));
                }
            }
            break;

        case UMS_PROP_SRS_RT_DUR_LIMIT_EFFECT:
            ums_str = U("FIRST");
            break;

        case UMS_PROP_SRS_RT_STATE:
            ums_str = GetRTStateStr(booking->booking_state.state);
            break;

        case UMS_PROP_SRS_RT_PHASE:
            ums_str = GetRTPhaseStr(booking->booking_state.state);
            break;

        case UMS_PROP_SRS_RT_CURR_ERRORS:
            ums_str = U("");

            /* Is there a conflict etc. ? */
            if (booking->booking_state.state == UMS_CAT_ST_IDLE_ATRISK)
            {
                ums_str = GetRTCurrentErrorsStr(booking->booking_state.task_err);
                if (ums_str == NULL)
                {
                    UMS_LOG_ERROR(("GetRTCurrentErrorsStr failed"));
                    ret_status = UMS_STATUS_FAILED;
                }
            }
            break;

        case UMS_PROP_SRS_RT_ERR_HIST:
            ums_str = U("");
            break;

        case UMS_PROP_SRS_RT_PENDING_ERR:
            ums_str = U("");
            break;

        case UMS_PROP_SRS_RT_INFO_LIST:
            ums_str = U("");
            break;

        case UMS_PROP_SRS_RT_PROG_CODE:
            if (booking->srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
            {
                ums_str = booking->u.program_code.code;
            }
            break;

        case UMS_PROP_SRS_RT_PROG_CODE_TYPE:
            if (booking->srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
            {
                ums_str = f_prog_code_type;
            }
            break;

        case UMS_PROP_SRS_RT_CHAN_ID_TYPE:
            ums_str = f_loc_type;
            break;

        default:
            UMS_LOG_ERROR(("Unknown property %d", prop));
            break;
    }

    if ((ret_status == UMS_STATUS_OK) && (ums_str != NULL))
    {
        ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                   prop,
                                                   ums_str);
    }

    return ret_status;
}

/** Adds a RecordSchedule string property.
 *
 * \p signup will be NULL if this is a booking.
 * \p booking will be NULL if this is a signup.
 *
 * @param[in] item - <item> element in SRS doc to add property to.
 *
 * @param[in] prop - property to add.
 *
 * @param[in] booking - details of booking, can be NULL.
 *
 * @param[in] signup - details of signup, can be NULL.
 *
 * @retval #UMS_STATUS_OK - property appended.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
static SYSTEM_STATUS AddRSStringProp(SYSTEMUTIL_XML_Element_t item,
                                     enum  ums_srs_property prop,
                                     const struct UMS_CAT_Booking_Info *booking,
                                     const struct UMS_CAT_Signup_Info *signup)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    char matched_id[STR_FORMATTED_UINT_STORAGE];
    const UMS_String ums_str = NULL;
    UMS_DECLARE_FN();

    switch (prop)
    {
        case UMS_PROP_SRS_TITLE:

            if (booking != NULL)
            {
                ums_str = booking->title;
            }
            else
            {
                ums_str = signup->title;
            }

            if (ums_str == NULL)
            {
                UMS_LOG_ERROR(("Missing title"));
                ret_status = UMS_STATUS_FAILED;
            }
            break;

        case UMS_PROP_SRS_CLASS:
        {
            enum UMS_CAT_SRS_Class srs_class;

            if (booking != NULL)
            {
                srs_class = booking->srs_class;
            }
            else
            {
                srs_class = signup->srs_class;
            }

            ums_str = GetSrsClassStr(srs_class);

            if (ums_str == NULL)
            {
                UMS_LOG_ERROR(("Missing srs_class"));
                ret_status = UMS_STATUS_FAILED;
            }
            break;
        }

        case UMS_PROP_SRS_PRIORITY:
            ums_str = U("L1");
            break;

        case UMS_PROP_SRS_DES_PRIORITY:
            ums_str = U("DEFAULT");
            break;

        case UMS_PROP_SRS_DES_PRIORITY_TYPE:
            ums_str = f_priority_type;
            break;

        case UMS_PROP_SRS_REC_DST:
            if (booking != NULL)
            {
                ums_str = booking->recording_storage_unit;
            }
            else
            {
                ums_str = signup->recording_storage_unit;
            }

            if (ums_str == NULL)
            {
                UMS_LOG_ERROR(("Missing recording_storage_unit"));
                ret_status = UMS_STATUS_FAILED;
            }
            break;

        case UMS_PROP_SRS_REC_DST_MEDIA:
            if (booking != NULL)
            {
                ums_str = booking->recording_media_type;
            }
            else
            {
                ums_str = signup->recording_media_type;
            }

            if (ums_str == NULL)
            {
                UMS_LOG_ERROR(("Missing recording_media_type"));
                ret_status = UMS_STATUS_FAILED;
            }
            break;

        case UMS_PROP_SRS_REC_DST_PREF:
            ums_str = U("1");
            break;

        case UMS_PROP_SRS_DES_QUALITY:
            {
                ums_str = U("AUTO");
                if (booking != NULL)
                {
                    if (NULL != booking->desired_rec_quality)
                    {
                        ums_str = booking->desired_rec_quality;
                    }
                }
                else
                {
                    if (NULL != signup->desired_rec_quality)
                    {
                        ums_str = signup->desired_rec_quality;
                    }
                }
            }
            break;

        case UMS_PROP_SRS_DES_QUALITY_TYPE:
            {
                ums_str = U("DEFAULT");
                if (booking != NULL)
                {
                    if (NULL != booking->desired_rec_quality)
                    {
                        ums_str = f_quality_type;
                    }
                }
                else
                {
                    if (NULL != signup->desired_rec_quality)
                    {
                        ums_str = f_quality_type;
                    }
                }
            }
            break;

        case UMS_PROP_SRS_CDS_ID:
            /* This is explicitly handled elsewhere as we may also need to add
             * a cdsReference as well. */
             break;

        case UMS_PROP_SRS_MATCHING_ID:
            if ((signup != NULL) && (signup->srs_class == UMS_CAT_SRS_CLASS_CONTENTID))
            {
                (void)snprintf(matched_id, sizeof(matched_id),
                               "%u", signup->u.content_id.id);
                ums_str = (UMS_String)matched_id;
            }
            break;

        case UMS_PROP_SRS_MATCHING_ID_TYPE:
            if ((signup != NULL) && (signup->srs_class == UMS_CAT_SRS_CLASS_CONTENTID))
            {
                if (signup->u.content_id.type == UMS_CAT_CT_SERIES)
                {
                    ums_str = f_series_type;
                }
                else if (signup->u.content_id.type == UMS_CAT_CT_PUSH)
                {
                    ums_str = f_push_type;
                }
                else
                {
                    UMS_LOG_ERROR(("Unrecognised content id type : %d",
                                   signup->u.content_id.type));
                }
            }
            break;

        case UMS_PROP_SRS_SCH_STATE:
        {
            enum UMS_CAT_SRS_ScheduleState schState;
            uint32_t abnormal_tasks_exist;

            if (booking != NULL)
            {

                ret_status = MapBookingStateToSchState(booking,
                                                       &schState,
                                                       &abnormal_tasks_exist);
                if (ret_status == UMS_STATUS_OK)
                {
                    ums_str = f_schedule_state_str[schState];
                }
            }
            else
            {
                schState = signup->scheduleState;
                if ((schState < UMS_CAT_SRS_SCH_STATE_OPER) ||
                    (schState > UMS_CAT_SRS_SCH_STATE_ERROR))
                {
                    UMS_LOG_ERROR(("Unrecognised scheduleState %u",
                                    schState));
                    ret_status = UMS_STATUS_FAILED;
                }
                else
                {
                    ums_str = f_schedule_state_str[schState];
                }
            }
            break;
        }

        case UMS_PROP_SRS_CURR_ERRORS:
        {
            enum UMS_CAT_SRS_ScheduleState schState;
            uint32_t abnormal_tasks_exist;
            enum UMS_CAT_TASK_ERR task_err;

            if (booking != NULL)
            {

                ret_status = MapBookingStateToSchState(booking,
                                                       &schState,
                                                       &abnormal_tasks_exist);
                task_err = booking->booking_state.task_err;
            }
            else
            {
                schState = signup->scheduleState;
                task_err = signup->task_err;

                if ((schState < UMS_CAT_SRS_SCH_STATE_OPER) ||
                    (schState > UMS_CAT_SRS_SCH_STATE_ERROR))
                {
                    UMS_LOG_ERROR(("Unrecognised scheduleState %u",
                                    schState));
                    ret_status = UMS_STATUS_FAILED;
                }
            }

            if (ret_status == UMS_STATUS_OK)
            {
                if (schState == UMS_CAT_SRS_SCH_STATE_ERROR)
                {
                    ums_str = GetRSCurrentErrorsStr(task_err);
                    if (ums_str == NULL)
                    {
                        UMS_LOG_ERROR(("GetRSCurrentErrorsStr failed"));
                        ret_status = UMS_STATUS_FAILED;
                    }
                }
                else
                {
                    ums_str = U("");
                }
            }
            break;
        }

        case UMS_PROP_SRS_DUR_LIMIT_EFFECT:
            ums_str = U("FIRST");
            break;

        case UMS_PROP_SRS_ACTIVE_PERIOD:
            if (signup != NULL)
            {
                if (signup->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
                {
                    ums_str = GetActivePeriodStr(&signup->u.cds_non_epg.rec_limits);
                }
                else
                {
                    if (signup->srs_class == UMS_CAT_SRS_CLASS_CONTENTID)
                    {
                        ums_str = GetActivePeriodStr(&signup->u.content_id.rec_limits);
                    }
                }
            }
            break;

        case UMS_PROP_SRS_PROG_CODE:
            if (booking != NULL)
            {
                if (booking->srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
                {
                    ums_str = booking->u.program_code.code;
                }
            }
            else
            {
                if (signup->srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
                {
                    ums_str = signup->u.program_code.code;
                }
            }
            break;

        case UMS_PROP_SRS_PROG_CODE_TYPE:
            if (booking != NULL)
            {
                if (booking->srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
                {
                    ums_str = f_prog_code_type;
                }
            }
            else
            {
                if (signup->srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
                {
                    ums_str = f_prog_code_type;
                }
            }
            break;

        case UMS_PROP_SRS_ADD_STATUS_INFO:
            if (booking != NULL)
            {
                ums_str = GetAdditionalStatusInfoStr(booking->booking_state.task_err);
            }
            else
            {
                ums_str = GetAdditionalStatusInfoStr(signup->task_err);
            }
            break;

        default:
            UMS_LOG_ERROR(("Unknown property %d", prop));
            break;
    }

    if ((ret_status == UMS_STATUS_OK) && (ums_str != NULL))
    {
        ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                   prop,
                                                   ums_str);
    }

    return ret_status;
}

/** Adds a RecordTask uint property.
 *
 * @param[in] item - <item> element in SRS doc to add property to.
 *
 * @param[in] prop - property to add.
 *
 * @param[in] booking - details of booking.
 *
 * @param[in] srs_state - details of task state.
 *
 * @retval #UMS_STATUS_OK - property appended.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
static SYSTEM_STATUS AddRTUintProp(SYSTEMUTIL_XML_Element_t item,
                                   enum ums_srs_property prop,
                                   const struct UMS_CAT_Booking_Info *booking)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    uint32_t uint_val = 0u;
    bool skip = false;
    UMS_DECLARE_FN();

    switch (prop)
    {
        case UMS_PROP_SRS_RT_DURATION:
            uint_val = booking->duration;
            break;

        case UMS_PROP_SRS_RT_RECORDING:
            uint_val = UMS_CAT_GET_LST(booking->booking_state.low_level_state_bit_arr,
                                       UMS_CAT_LST_RECORDING);
            break;

        case UMS_PROP_SRS_RT_BITS_RECD:
            uint_val = UMS_CAT_GET_LST(booking->booking_state.low_level_state_bit_arr,
                                       UMS_CAT_LST_SOME_BITS_REC);
            break;

        case UMS_PROP_SRS_RT_BITS_MISS:
            uint_val = UMS_CAT_GET_LST(booking->booking_state.low_level_state_bit_arr,
                                       UMS_CAT_LST_SOME_BITS_MISSING);
            break;

        case UMS_PROP_SRS_RT_FTL_ERR:
            uint_val = UMS_CAT_GET_LST(booking->booking_state.low_level_state_bit_arr,
                                       UMS_CAT_LST_FATAL_ERROR);
            break;

        case UMS_PROP_SRS_RT_FB_RECD:
            uint_val = UMS_CAT_GET_LST(booking->booking_state.low_level_state_bit_arr,
                                       UMS_CAT_LST_FIRST_BITS_REC);

            if (uint_val == UMS_CAT_LST_NB_ANY)
            {
                skip = true;
            }
            break;

        case UMS_PROP_SRS_RT_LB_RECD:
            uint_val = UMS_CAT_GET_LST(booking->booking_state.low_level_state_bit_arr,
                                       UMS_CAT_LST_LAST_BITS_REC);

            if (uint_val == UMS_CAT_LST_NB_ANY)
            {
                skip = true;
            }
            break;

        case UMS_PROP_SRS_RT_SDT_MET:
            uint_val = UMS_CAT_GET_LST(booking->booking_state.low_level_state_bit_arr,
                                       UMS_CAT_LST_START_DATE_TIME_MET);

            if (uint_val == UMS_CAT_LST_NB_ANY)
            {
                skip = true;
            }
            break;

        case UMS_PROP_SRS_RT_EDT_MET:
            uint_val = UMS_CAT_GET_LST(booking->booking_state.low_level_state_bit_arr,
                                       UMS_CAT_LST_END_DATE_TIME_MET);

            if (uint_val == UMS_CAT_LST_NB_ANY)
            {
                skip = true;
            }
            break;

        case UMS_PROP_SRS_RT_DUR_LIMIT:
            /* This value is currently not defined so set it to INFINITY */
            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                       prop,
                                                       U("INFINITY"));
            skip = true;
            break;

        default:
            UMS_LOG_ERROR(("Unknown property %d", prop));
            break;
    }

    if (!skip)
    {
        ret_status = UMS_SRSS_XML_AddUintProp(item,
                                              prop,
                                              uint_val);
    }

    return ret_status;
}

/** Adds a RecordSchedule uint property.
 *
 * Either \p booking or \p signup will be defined.
 *
 * @param[in] item - <item> element in SRS doc to add property to.
 *
 * @param[in] prop - property to add.
 *
 * @param[in] booking - details of booking, can be NULL.
 *
 * @param[in] signup - details of signup, can be NULL.
 *
 * @retval #UMS_STATUS_OK - property appended.
 *
 * @retval #UMS_STATUS_FAILED - generic error.
 */
static SYSTEM_STATUS AddRSUintProp(SYSTEMUTIL_XML_Element_t item,
                                   enum ums_srs_property prop,
                                   const struct UMS_CAT_Booking_Info *booking,
                                   const struct UMS_CAT_Signup_Info *signup)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    uint32_t uint_val = 0u;
    bool skip = false;
    UMS_DECLARE_FN();

    switch (prop)
    {
        case UMS_PROP_SRS_DURATION:
            if (booking != NULL)
            {
                if (booking->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
                {
                    uint_val = booking->duration;
                }
                else
                {
                    skip = true;
                }
            }
            else
            {
                if (signup->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
                {
                    uint_val = signup->u.cds_non_epg.duration;
                }
                else
                {
                    skip = true;
                }
            }
            break;

        case UMS_PROP_SRS_DUR_LIMIT:
            if (booking != NULL)
            {
                if (booking->srs_class == UMS_CAT_SRS_CLASS_CDSEPG)
                {
                    /* This value is currently not defined so set it to INFINITY */
                    ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                               prop,
                                                               U("INFINITY"));
                }
                skip = true;
            }
            else
            {
                /* This property only applies to cdsEpg and since signups are created
                 * via cdsNonEpg (manual recurring booking) or contentID (series link)
                 * we can ignore. */
                skip = true;
            }
            break;

        case UMS_PROP_SRS_RS_TASK_COUNT:
            if (booking != NULL)
            {
                /* just a single booking */
                uint_val = 1u;
            }
            else
            {
                uint_val = signup->n_bookings;
            }
            break;

        case UMS_PROP_SRS_ABNORMAL_TASKS:
            if (booking != NULL)
            {
                enum UMS_CAT_SRS_ScheduleState schState;

                ret_status = MapBookingStateToSchState(booking,
                                                       &schState,
                                                       &uint_val);
            }
            else
            {
                uint_val = 0u;

                if (signup->abnormal_tasks_exist == true)
                {
                    uint_val = 1u;
                }
            }
            break;

        case UMS_PROP_SRS_MAX_REC_TASKS:
            skip = true;

            if (signup != NULL)
            {
                if (signup->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
                {
                    uint_val = signup->u.cds_non_epg.rec_limits.max_num_recordings;
                    skip = false;
                }
                else
                {
                    if (signup->srs_class == UMS_CAT_SRS_CLASS_CONTENTID)
                    {
                        uint_val = signup->u.content_id.rec_limits.max_num_recordings;
                        skip = false;
                    }
                }
            }
            break;

        default:
            UMS_LOG_ERROR(("Unknown property %d", prop));
            ret_status = UMS_STATUS_FAILED;
            break;
    }

    if ((ret_status == UMS_STATUS_OK) && (skip == false))
    {
        ret_status = UMS_SRSS_XML_AddUintProp(item,
                                              prop,
                                              uint_val);
    }

    return ret_status;
}

/** Adds a RecordSchedule locator property.
 *
 * Either \p booking or \p signup will be defined.
 *
 * @param[in] item - <item> element in SRS doc to add property to.
 *
 * @param[in] prop - property to add.
 *
 * @param[in] booking - details of booking, can be NULL.
 *
 * @param[in] signup - details of signup, can be NULL.
 *
 * @retval #UMS_STATUS_OK - property appended.
 *
 * @retval #UMS_STATUS_FAILED - generic error.
 */
static SYSTEM_STATUS AddRSLocProp(SYSTEMUTIL_XML_Element_t item,
                                   enum ums_srs_property prop,
                                   const struct UMS_CAT_Booking_Info *booking,
                                   const struct UMS_CAT_Signup_Info *signup)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    SYSTEMLOCATOR_Handle locator = SYSTEMLOCATOR_NULL_HANDLE;
    UMS_DECLARE_FN();

    switch(prop)
    {
        case UMS_PROP_SRS_CDS_ID:
            /* We add this later on when adding the CDS metadata */
            break;

        default:
            ret_status = UMS_STATUS_FAILED;
            UMS_LOG_ERROR(("Unrecognised locator property %d", prop));
            break;
    }

    if (locator != SYSTEMLOCATOR_NULL_HANDLE)
    {
        ret_status = UMS_SRSS_XML_AddLocatorProp(item,
                                                 prop,
                                                 locator);
    }

    return ret_status;
}

/** Adds requested CDS properties to recordTask.
 *
 * @param[in] item - SRS item to add the CDS properties to.
 *
 * @param[in] booking_id - booking id.
 *
 * @param[in] cds_props - CDS properties to add.
 *
 * @retval #UMS_STATUS_OK - CDS properties appended.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
static SYSTEM_STATUS AddRTCDSProperties(SYSTEMUTIL_XML_Element_t item,
                                        uint32_t booking_id,
                                        struct bit_array *cds_props)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEM_STATUS status;
    struct dxml_doc cds_xdoc;
    uint8_t cds_obj_id[UMS_BOUND_CDS_OBJ_ID_MAX_BUFSIZE];
    const UMS_String prefix;
    size_t prefix_len;
    UMS_DECLARE_FN();

    /* Check bookings prefix has been configured */
    UMS_SRSS_GetBookingsCDSPrefix(&prefix, &prefix_len);

    if (prefix_len == 0u)
    {
        UMS_LOG_ERROR(("Bookings CDS prefix not configured"));
    }
    else
    {
        status = UMS_DXML_create_doc(&cds_xdoc, f_cds_item_buf,
                                     (size_t)UMS_PRJ_MAX_CDS_ITEM_MD_SIZE);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            size_t len;
            uint8_t booking_str[UMS_FMT_STR_FORMATTED_UINT_STORAGE];

            UMS_FormatUint32(booking_id, booking_str);

            if (UMS_CDSS_CreateObjectId(cds_obj_id, sizeof(cds_obj_id),
                                        prefix, booking_str) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_CDSS_CreateObjectId failed"));
            }
            else if (UMS_CDSS_FormatItemMD(&cds_xdoc,
                                           cds_obj_id,
                                           cds_props)
               != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_LOG_ERROR(("Failed to get CDS properties"));
            }
            else if (!SYSTEM_STATUS_IS_OK(
                         UMS_DXML_close_doc(&cds_xdoc, &len)))
            {
                UMS_LOG_ERROR(("UMS_DXML_close_doc failed"));
            }
            else
            {
                ret_status = UMS_SRSS_XML_AddCDSRefProps(item,
                                                         f_cds_item_buf,
                                                         cds_obj_id,
                                                         U("recordedCDSObjectID"),
                                                         U("recObj001"));
            }
        }
        else
        {
            UMS_LOG_ERROR(("Failed to create CDS doc"));
        }
    }

    return ret_status;
}

/** Adds requested CDS properties to recordSchedule.
 *
 * @param[in] item - SRS item to add the CDS properties to.
 *
 * @param[in] cds_locator - CDS locator info
 *
 * @param[in] cds_props - CDS properties to add.
 *
 * @retval #UMS_STATUS_OK - CDS properties appended.
 *
 * @retval #UMS_STATUS_FAILED - generic error.
 */
static SYSTEM_STATUS AddRSCDSProperties(SYSTEMUTIL_XML_Element_t item,
                                        const struct cds_locator *cds_locator,
                                        struct bit_array *cds_props)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEM_STATUS status;
    struct dxml_doc cds_xdoc;
    const UMS_String cds_obj_id;
    uint32_t largest_value;
    uint32_t idx;
    UMS_DECLARE_FN();

    /* locator will be NULL if the class is not cdsEpg or CdsNonEpg, so we don't
     * add scheduledCDSObjectID. */
    if (cds_locator->locator == SYSTEMLOCATOR_NULL_HANDLE)
    {
        ret_status = UMS_STATUS_OK;
    }
    else
    {
        UMS_String cds_doc = NULL;

        cds_obj_id = GetCdsObjIdFromLoc(cds_locator);

        if (cds_obj_id != NULL)
        {
            /* are there any CDS properties to add? */
            largest_value = UMS_BITARRAY_GetLargestValue(cds_props);

            for (idx = 0u; idx <= largest_value; idx++)
            {
                if (UMS_BITARRAY_CheckBit(cds_props, idx))
                {
                    break;
                }
            }

            if (idx <= largest_value)
            {
                cds_doc = f_cds_item_buf;
                status = UMS_DXML_create_doc(&cds_xdoc, cds_doc,
                                             (size_t)UMS_PRJ_MAX_CDS_ITEM_MD_SIZE);

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    size_t len;
                    int32_t upnp_err;

                    upnp_err = UMS_CDSS_FormatItemMD(&cds_xdoc,
                                                     cds_obj_id,
                                                     cds_props);

                    /* For some UMS clients the original CDS object e.g. event
                     * may no longer exist. In this case we don't want to fail
                     * the browse request, we just won't add the cdsReference */
                    if (upnp_err == UPNP_SOAP_E_CDS_NO_SUCH_OBJECT)
                    {
                        cds_doc = NULL;
                        UMS_LOG_INFO(("CDS obj %s no longer exists", cds_obj_id));
                        ret_status = UMS_STATUS_OK;
                    }
                    else if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        UMS_LOG_ERROR(("Failed to get CDS properties"));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(
                                 UMS_DXML_close_doc(&cds_xdoc, &len)))
                    {
                        UMS_LOG_ERROR(("UMS_DXML_close_doc failed"));
                    }
                    else
                    {
                        ret_status = UMS_STATUS_OK;
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Failed to create CDS doc"));
                }
            }
            else
            {
                /* no properties to add */
                ret_status = UMS_STATUS_OK;
            }

            if (ret_status == UMS_STATUS_OK)
            {
                ret_status = UMS_SRSS_XML_AddCDSRefProps(item,
                                                         cds_doc,
                                                         cds_obj_id,
                                                         U("scheduledCDSObjectID"),
                                                         U("schObj001"));
            }
        }
    }

    return ret_status;
}

/** Adds SRS RecordTask properties to <item> element of SRS doc.
 *
 * @param[in] item - <item> element in SRS doc to add properties to.
 *
 * @param[in] list - bookings or signups list.
 *
 * @param[in] booking_id - booking id of RecordTask.
 *
 * @param[in] srs_props - bit array of SRS properties to add.
 *
 * @param[in] cds_props - bit array of CDS properties to add.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - properties appended.
 * @retval SRS_E_INVALID_RT - specified booking does not exist.
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED - Generic error.
 */
static int32_t AddRTPropsToSRSdoc(SYSTEMUTIL_XML_Element_t item,
                                  UMS_CAT_LIST_HANDLE list,
                                  uint32_t booking_id,
                                  const struct bit_array *srs_props,
                                  struct bit_array *cds_props)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEM_STATUS status;
    enum ums_srs_property prop;
    enum ums_srs_property largest_value;
    struct UMS_CAT_Booking_Info booking;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    UMS_DECLARE_FN();

    memset(&booking, 0 , sizeof(booking));

    status = cat_cbs->get_booking_info_cb(list, booking_id, &booking);

    if (status != UMS_CAT_STATUS_OK)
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
    else
    {
        largest_value = (enum ums_srs_property)UMS_BITARRAY_GetLargestValue(srs_props);

        for (prop = UMS_PROP_SRS_UNDEF; prop <= largest_value; prop++)
        {
            if (UMS_BITARRAY_CheckBit(srs_props, (uint32_t)prop))
            {
                enum ums_srs_prop_type prop_type = UMS_SRSS_PROP_GetType(prop);

                switch (prop_type)
                {
                    case PROP_STRING:
                    case PROP_STR_LIST:
                        /* Note: properties such as UMS_PROP_SRS_RT_ERR_HIST etc.
                         * are defined as string lists but as we are currently
                         * setting these blank, there is no string list
                         * processing here. */
                        if (prop == UMS_PROP_SRS_RT_REC_CDS_ID)
                        {
                            status = AddRTCDSProperties(item, booking_id, cds_props);
                        }
                        else
                        {
                            status = AddRTStringProp(item,
                                                     prop,
                                                     booking_id,
                                                     &booking);
                        }
                        break;

                    case PROP_UINT:
                    case PROP_DDUR_S:
                        status = AddRTUintProp(item,
                                               prop,
                                               &booking);
                        break;

                    case PROP_LOCATOR:
                        if (prop == UMS_PROP_SRS_RT_CHAN_ID)
                        {
                            status = UMS_SRSS_XML_AddLocatorProp(item,
                                                                 prop,
                                                                 booking.channel);
                        }
                        else
                        {
                            UMS_LOG_ERROR(("Unrecognised locator property %d", prop));
                        }
                        break;

                    case PROP_TIME:

                        status = UMS_SRSS_XML_AddTimeProp(item,
                                                          prop,
                                                          booking.time);
                        break;

                    default:
                        UMS_LOG_ERROR(("Unrecognised property type %d", prop_type));
                        break;
                }

                if (status != UMS_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Failed to add property %d", prop));
                    break;
                }
            }
        }

        if (cat_cbs->free_booking_info_cb(&booking) != UMS_CAT_STATUS_OK)
        {
            UMS_LOG_ERROR(("Free booking info failed for booking %u", booking_id));
        }
    }

    if (status == UMS_STATUS_OK)
    {
        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }
    else
    {
        UMS_LOG_ERROR(("Failed to add SRS properties"));
    }

    return upnp_error_code;
}

/** Adds SRS RecordSchedule properties to <item> element of SRS doc.
 *
 * @param[in] item - <item> element in SRS doc to add properties to.
 *
 * @param[in] list - bookings or signups list.
 *
 * @param[in] record_id - booking/signup id of RecordSchedule.
 *
 * @param[in[ is_signup - true if this refers to a signup, false for a booking.
 *
 * @param[in] srs_props - bit array of SRS properties to add.
 *
 * @param[out] cds_locator - CDS locator class info.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - properties appended.
 * @retval SRS_E_INVALID_RS - specified booking/signup does not exist.
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED - generic error.
 */
static int32_t AddRSPropsToSRSdoc(SYSTEMUTIL_XML_Element_t item,
                                  UMS_CAT_LIST_HANDLE list,
                                  uint32_t record_id,
                                  bool is_signup,
                                  const struct bit_array *srs_props,
                                  struct cds_locator *cds_locator)
{
    int32_t upnp_error_code;
    SYSTEM_STATUS status;
    enum ums_srs_property prop;
    enum ums_srs_property largest_value;
    struct UMS_CAT_Booking_Info booking;
    struct UMS_CAT_Signup_Info signup;
    struct UMS_CAT_Booking_Info *pBooking;
    struct UMS_CAT_Signup_Info *pSignup;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    UMS_DECLARE_FN();

    memset(&booking, 0 , sizeof(booking));
    memset(&signup, 0 , sizeof(signup));

    upnp_error_code = GetRecSchedInfo(list,
                                      record_id,
                                      is_signup,
                                      &booking,
                                      &signup,
                                      cds_locator);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (is_signup == true)
        {
            pBooking = NULL;
            pSignup = &signup;
        }
        else
        {
            pBooking = &booking;
            pSignup = NULL;
        }

        status = UMS_STATUS_FAILED;

        largest_value = (enum ums_srs_property)UMS_BITARRAY_GetLargestValue(srs_props);

        for (prop = UMS_PROP_SRS_UNDEF; prop <= largest_value; prop++)
        {
            if (UMS_BITARRAY_CheckBit(srs_props, (uint32_t)prop))
            {
                enum ums_srs_prop_type prop_type = UMS_SRSS_PROP_GetType(prop);

                switch (prop_type)
                {
                    case PROP_STRING:
                    case PROP_STR_LIST:
                        /* Note: properties such as UMS_PROP_SRS_CURR_ERRORS etc.
                         * are defined as string lists but as we are currently
                         * setting a default value, there is no explicit string
                         * list processing here. */
                        status = AddRSStringProp(item,
                                                 prop,
                                                 pBooking,
                                                 pSignup);
                        break;

                    case PROP_UINT:
                    case PROP_DDUR_S:
                        status = AddRSUintProp(item,
                                               prop,
                                               pBooking,
                                               pSignup);
                        break;

                    case PROP_LOCATOR:
                        status = AddRSLocProp(item,
                                              prop,
                                              pBooking,
                                              pSignup);
                        break;

                    case PROP_TIME:
                        if (prop == UMS_PROP_SRS_START_TIME)
                        {
                            if (pBooking != NULL)
                            {
                                if (pBooking->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
                                {
                                    if (pBooking->time != SYSTEMTIME_TIMEDATE_INVALID)
                                    {
                                        status = UMS_SRSS_XML_AddTimeProp(item,
                                                                          prop,
                                                                          pBooking->time);
                                    }
                                }
                            }
                            else
                            {
                                if (pSignup != NULL)
                                {
                                    if (pSignup->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
                                    {
                                        status = UMS_SRSS_XML_AddMdateProp(
                                                        item,
                                                        prop,
                                                       &pSignup->u.cds_non_epg.mdate);
                                    }
                                }
                            }
                        }
                        else
                        {
                            UMS_LOG_ERROR(("Unrecognised time property %d", prop));
                        }
                        break;

                    default:
                        UMS_LOG_ERROR(("Unrecognised property type %d", prop_type));
                        break;
                }

                if (status != UMS_STATUS_OK)
                {
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    UMS_LOG_ERROR(("Failed to add property %d", prop));
                    break;
                }
            }
        }

        if (is_signup == true)
        {
            if (cat_cbs->free_signup_info_cb(&signup) != UMS_CAT_STATUS_OK)
            {
                UMS_LOG_ERROR(("Free signup info failed for signup %u", record_id));
            }
        }
        else
        {
            if (cat_cbs->free_booking_info_cb(&booking) != UMS_CAT_STATUS_OK)
            {
                UMS_LOG_ERROR(("Free booking info failed for booking %u", record_id));
            }
        }

        if (status == UMS_STATUS_OK)
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
        else
        {
            UMS_LOG_ERROR(("Failed to add SRS recordSchedule properties"));
        }
    }

    return upnp_error_code;

}

/** Adds the set of properties belonging to the specified namespace to the
 *  appropriate SRS or CDS bit array of properties.
 *
 * @param[in] filter - namespace filter of the form '<namespace prefix>:*'
 *
 * @param[in] ns_len - length of namespace prefix.
 *
 * @param[in] is_record_task - true if this refers to a recordTask.
 *                             false if this refers to a recordSchedule.
 *
 * @param[out] srs_props - bit array to add SRS properties to.
 *
 * @param[out] cds_props - bit array to add CDS properties to.
 */
static void AddNamespaceProperties(const UMS_String filter,
                                   size_t ns_len,
                                   bool is_record_task,
                                   struct bit_array *srs_props,
                                   struct bit_array *cds_props)
{
    uint32_t idx;
    uint32_t num_ns;
    struct ns_map *ns_map;

    if (is_record_task == true)
    {
        num_ns = f_num_rt_ns;
        ns_map = f_rt_ns_map;
    }
    else
    {
        num_ns = f_num_rs_ns;
        ns_map = f_rs_ns_map;
    }

    /* find matching namespace set of properties */
    for (idx = 0u; idx < num_ns; idx++)
    {
        if (ustrncmp(ns_map[idx].ns_name,
                     filter,
                     ns_len) == 0)
        {
            if (ustrcmp(ns_map[idx].ns_name,
                        "srs") == 0)
            {
                UMS_BITARRAY_BitwiseOREquals(
                      ns_map[idx].properties,
                      srs_props,
                      srs_props);
            }
            else
            {
                UMS_BITARRAY_BitwiseOREquals(
                      ns_map[idx].properties,
                      cds_props,
                      cds_props);
            }
            break;
        }
    }
}

/** Adds a property to the appropriate SRS or CDS bit array.
 *
 * @param[in] prop_str - property to add.
 *
 * @param[out] srs_props - bit array to add SRS property to. Bits are set
 *                         according to the SRS property id.
 *
 * @param[out] cds_props - bit array to add CDS property to. Bits are set
 *                         according to the Property Group property id for
 *                         the bookings container.
 */
static void AddProperty(const UMS_String prop_str,
                        struct bit_array *srs_props,
                        struct bit_array *cds_props)
{
    enum ums_srs_property srs_prop;
    UMS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    /* All SRS properties must begin with the srs namespace */
    if (ustrncmp(prop_str, "srs:", 4u) == 0)
    {
        srs_prop = UMS_SRSS_PROP_GetSrsProp(prop_str);

        if (srs_prop != UMS_PROP_SRS_UNDEF)
        {
            UMS_String at;

            UMS_BITARRAY_SetBit(srs_props,
                                (uint32_t)srs_prop);

            /* srs spec. says that if a dependent property is included in the
             * filter e.g. taskDurationLimit@effect then its associated
             * independent property must also be added e.g. taskDurationLimit */
            at = ustrchr(prop_str, '@');

            if (at != NULL)
            {
                uint8_t prop_name[MAX_PROP_NAME_LEN];
                size_t prop_len;

                prop_len = at - prop_str;
                strncpy((char *)prop_name, (char *)prop_str, prop_len);
                prop_name[prop_len] = 0u;

                srs_prop = UMS_SRSS_PROP_GetSrsProp(prop_name);

                if (srs_prop != UMS_PROP_SRS_UNDEF)
                {
                    UMS_BITARRAY_SetBit(srs_props,
                                        (uint32_t)srs_prop);
                }
                else
                {
                    UMS_LOG_WARN(("Unrecognised property %s", prop_name));
                }
            }
            else
            {
                uint32_t idx;

                /* certain optional properties have a required dependent 'type'
                 * property i.e. @type. So if we are adding one of these optional
                 * properties we also need to add the corresponding type property
                 * to the filter. */

                for (idx = 0u; idx < ARRAY_SIZE(f_prop_type_map); idx++)
                {
                    if (f_prop_type_map[idx].property == srs_prop)
                    {
                        UMS_BITARRAY_SetBit(srs_props,
                                            (uint32_t)f_prop_type_map[idx].property_type);
                        break;
                    }
                }
            }
        }
        else
        {
            UMS_LOG_WARN(("Unrecognised property %s", prop_str));
        }
    }
    else
    {
        uint32_t prop_id;

        /* Wasn't a SRS property so try converting to a CDS property. The
         * returned property is in terms of its UMS property id. */
        prop_id = UMS_CDSS_GetCDSPropId(prop_str);

        if (prop_id != UMS_PROP_UNDEFINED_ID)
        {
            UMS_BITARRAY_SetBit(cds_props, prop_id);
        }
        else
        {
            UMS_LOG_ERROR(("Unrecognised property %s", prop_str));
        }
    }
}

/** Gets a bit array of SRS and CDS properties based on the supplied filter.
 *
 * @param[in] filter - property filter CSV list.
 *
 * @param[in] is_record_task - true if this refers to a recordTask.
 *                             false if this refers to a recordSchedule.
 *
 * @param[out] srs_props - corresponding SRS properties.
 *
 * @param[out] cds_props - corresponding CDS properties.
 *
 * @retval #UMS_STATUS_OK - properties added to bit arrays.
 *
 * @retval #UMS_STATUS_FAILED - generic error.
 */
static SYSTEM_STATUS GetPropertyFilters(const UMS_String filter,
                                        bool is_record_task,
                                        struct bit_array **srs_props,
                                        struct bit_array **cds_props)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEM_STATUS status = UMS_STATUS_OK;
    struct bit_array *srs_props_bits;
    struct bit_array *cds_props_bits = NULL;
    UMS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    /* Bits will be set according to SRS property id */
    srs_props_bits = UMS_BITARRAY_Alloc((uint32_t)UMS_PROP_SRS_LASTVALUE - 1u);

    if (srs_props_bits == NULL)
    {
        UMS_LOG_ERROR(("Failed to allocate srs bit array"));
        status = UMS_STATUS_FAILED;
    }

    if (status == UMS_STATUS_OK)
    {
        /* For RS, CDS props can refer to EPG and services containers.
         * For RT, CDS props can refer to bookings container. So in
         * order to store them in the same bit array we use the UMS property id.
         */
        cds_props_bits = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

        if (cds_props_bits == NULL)
        {
            UMS_LOG_ERROR(("Failed to allocate cds bit array"));
            UMS_BITARRAY_Free(srs_props_bits);
            status = UMS_STATUS_FAILED;
        }
    }

    if (status == UMS_STATUS_OK)
    {
        /* the required RT or RS properties must always be returned irrespective of
         * what the filter specifies.
         */
        UMS_BITARRAY_BitwiseOREquals(srs_props_bits,
                                     GetReqSrsPropsBitArr(is_record_task),
                                     srs_props_bits);

        if (filter == NULL)
        {
            /* If no filter is specified then only the required SRS properties are
             * returned.
             */
            *srs_props = srs_props_bits;
            *cds_props = cds_props_bits;
            ret_status = UMS_STATUS_OK;
        }
        else
        {
            /* if filter is '*:*' then return all supported SRS and CDS properties */
            if (ustrcmp(filter, "*:*") == 0)
            {
                UMS_BITARRAY_BitwiseOREquals(srs_props_bits,
                                             GetAllSrsPropsBitArr(is_record_task),
                                             srs_props_bits);
                UMS_BITARRAY_BitwiseOREquals(cds_props_bits,
                                             GetAllCDSPropsBitArr(is_record_task),
                                             cds_props_bits);
                *srs_props = srs_props_bits;
                *cds_props = cds_props_bits;
                ret_status = UMS_STATUS_OK;
            }
            else if (ustrncmp(filter, "*:", 2u) == 0)
            {
                /* if filter starts with '*:' and is not '*:*', it's invalid */
                UMS_LOG_ERROR(("The filter %s is not valid", filter));

                /* tidy up */
                UMS_BITARRAY_Free(cds_props_bits);
                UMS_BITARRAY_Free(srs_props_bits);

                ret_status = UMS_STATUS_FAILED;
            }
            else
            {
                struct ums_csv_iterator *iter;

                /* Set the return status to OK now as if there any failures
                 * in processing the filter we will at least return the required
                 * SRS properties which we've already set.
                 */
                *srs_props = srs_props_bits;
                *cds_props = cds_props_bits;
                ret_status = UMS_STATUS_OK;

                /* filter is CSV list of properties so iterate through list */
                if (UMS_CSVIteratorCreate(filter, &iter) == UMS_STATUS_OK)
                {
                    UMS_String prop_str;

                    status = UMS_CSVIteratorNext(iter, &prop_str);

                    while (status == UMS_STATUS_OK)
                    {
                        /* SRS spec says that namespace prefixes MUST be included
                         * so look for ':'.
                         */
                        UMS_String colon = ustrchr(prop_str, ':');

                        if (colon != NULL)
                        {
                            size_t ns_len = colon - prop_str;

                            /* this will either be a specific property
                             * e.g. srs:title or <namespace>:* e.g. upnp:*
                             */
                            if ((char)*(colon + 1u) == '*')
                            {
                                AddNamespaceProperties(prop_str,
                                                       ns_len,
                                                       is_record_task,
                                                       srs_props_bits,
                                                       cds_props_bits);
                            }
                            else
                            {
                                AddProperty(prop_str,
                                            srs_props_bits,
                                            cds_props_bits);
                            }
                        }
                        else
                        {
                            UMS_LOG_ERROR(("Missing namespace %s", prop_str));
                        }

                        status = UMS_CSVIteratorNext(iter, &prop_str);
                    }

                    (void)UMS_CSVIteratorDestroy(iter);

                    /* If CDS properties have been specified then we need to
                     * ensure we add the appropiate CDS references */
                    if (UMS_BITARRAY_CountBits(cds_props_bits) != 0u)
                    {
                        if (is_record_task)
                        {
                            UMS_BITARRAY_SetBit(srs_props_bits,
                                                (uint32_t)UMS_PROP_SRS_RT_REC_CDS_ID);
                        }
                    }
                }
            }
        }
    }

    return ret_status;
}

/** Allocates RecordTask bit arrays used when processing the filter.
 *
 * @retval #UMS_STATUS_OK - bit arrays allocated.
 *
 * @retval #UMS_STATUS_FAILED - failed to allocate bit arrays.
 */
static SYSTEM_STATUS AllocateRTPropBitArrays(void)
{
    SYSTEM_STATUS ret_status;
    uint32_t idx;
    const UMS_String *ns_array;
    UMS_DECLARE_FN();

    ret_status = UMS_SRSS_GetSupportedNamespaces(SRS_DT_REC_TASK,
                                                 &f_num_rt_ns, &ns_array);

    if (ret_status != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to get supported namespaces"));
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_required_rt_props = UMS_BITARRAY_Alloc((uint32_t)UMS_PROP_SRS_LASTVALUE - 1u);

        if (f_required_rt_props == NULL)
        {
            UMS_LOG_ERROR(("Failed to allocate bit array"));
            ret_status = UMS_STATUS_FAILED;
        }
        else
        {
            for (idx = 0u; idx < ARRAY_SIZE(f_required_rt_prop_ids); idx++)
            {
                UMS_BITARRAY_SetBit(f_required_rt_props,
                                    (uint32_t)f_required_rt_prop_ids[idx]);
            }
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_all_rt_srs_props = UMS_BITARRAY_Alloc((uint32_t)UMS_PROP_SRS_LASTVALUE - 1u);

        if (f_all_rt_srs_props == NULL)
        {
            UMS_LOG_ERROR(("Failed to allocate bit array"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_all_rt_cds_props = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

        if (f_all_rt_cds_props == NULL)
        {
            UMS_LOG_ERROR(("Failed to allocate bit array"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_rt_ns_map = UMS_SV_calloc((size_t)f_num_rt_ns, sizeof(*f_rt_ns_map));

        if (f_rt_ns_map == NULL)
        {
            UMS_LOG_ERROR(("Failed to allocate namespace map"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        for (idx = 0u; idx < f_num_rt_ns; idx++)
        {
            f_rt_ns_map[idx].ns_name = ns_array[idx];

            if (ustrcmp(f_rt_ns_map[idx].ns_name, "srs") == 0)
            {
                f_rt_ns_map[idx].properties =
                    UMS_BITARRAY_Alloc((uint32_t)UMS_PROP_SRS_LASTVALUE - 1u);
            }
            else
            {
                /* CDS namespace */
                f_rt_ns_map[idx].properties =
                    UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());
            }

            if (f_rt_ns_map[idx].properties == NULL)
            {
                UMS_LOG_ERROR(("Failed to allocate bit array"));
                while (idx != 0u)
                {
                    idx--;
                    UMS_BITARRAY_Free(f_rt_ns_map[idx].properties);
                }
                (void)UMS_SV_free(f_rt_ns_map);
                ret_status = UMS_STATUS_FAILED;
                break;
            }
        }
    }

    if (ret_status == UMS_STATUS_FAILED)
    {
        if (f_all_rt_cds_props != NULL)
        {
            UMS_BITARRAY_Free(f_all_rt_cds_props);
        }

        if (f_all_rt_srs_props != NULL)
        {
            UMS_BITARRAY_Free(f_all_rt_srs_props);
        }

        if (f_required_rt_props != NULL)
        {
            UMS_BITARRAY_Free(f_required_rt_props);
        }
    }

    return ret_status;
}

/** Allocates RecordSchedule bit arrays used when processing the filter.
 *
 * @retval #UMS_STATUS_OK - bit arrays allocated.
 *
 * @retval #UMS_STATUS_FAILED - failed to allocate bit arrays.
 */
static SYSTEM_STATUS AllocateRSPropBitArrays(void)
{
    SYSTEM_STATUS ret_status;
    uint32_t idx;
    const UMS_String *ns_array;
    UMS_DECLARE_FN();

    ret_status = UMS_SRSS_GetSupportedNamespaces(SRS_DT_REC_SCHED,
                                                 &f_num_rs_ns, &ns_array);

    if (ret_status != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to get supported namespaces"));
    }
    else
    {
        f_required_rs_props = UMS_BITARRAY_Alloc((uint32_t)UMS_PROP_SRS_LASTVALUE - 1u);

        if (f_required_rs_props == NULL)
        {
            UMS_LOG_ERROR(("Failed to allocate bit array"));
            ret_status = UMS_STATUS_FAILED;
        }
        else
        {
            for (idx = 0u; idx < ARRAY_SIZE(f_required_rs_prop_ids); idx++)
            {
                UMS_BITARRAY_SetBit(f_required_rs_props,
                                    (uint32_t)f_required_rs_prop_ids[idx]);
            }
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_all_rs_srs_props = UMS_BITARRAY_Alloc((uint32_t)UMS_PROP_SRS_LASTVALUE - 1u);

        if (f_all_rs_srs_props == NULL)
        {
            UMS_LOG_ERROR(("Failed to allocate bit array"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_all_rs_cds_props = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

        if (f_all_rs_cds_props == NULL)
        {
            UMS_LOG_ERROR(("Failed to allocate bit array"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_rs_ns_map = UMS_SV_calloc((size_t)f_num_rs_ns, sizeof(*f_rs_ns_map));

        if (f_rs_ns_map == NULL)
        {
            UMS_LOG_ERROR(("Failed to allocate namespace map"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        for (idx = 0u; idx < f_num_rs_ns; idx++)
        {
            f_rs_ns_map[idx].ns_name = ns_array[idx];

            if (ustrcmp(f_rs_ns_map[idx].ns_name, "srs") == 0)
            {
                f_rs_ns_map[idx].properties =
                    UMS_BITARRAY_Alloc((uint32_t)UMS_PROP_SRS_LASTVALUE - 1u);
            }
            else
            {
                /* CDS namespace */
                f_rs_ns_map[idx].properties =
                    UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());
            }

            if (f_rs_ns_map[idx].properties == NULL)
            {
                UMS_LOG_ERROR(("Failed to allocate bit array"));
                while (idx != 0u)
                {
                    idx--;
                    UMS_BITARRAY_Free(f_rs_ns_map[idx].properties);
                }
                (void)UMS_SV_free(f_rs_ns_map);
                ret_status = UMS_STATUS_FAILED;
                break;
            }
        }
    }

    if (ret_status == UMS_STATUS_FAILED)
    {
        if (f_all_rs_cds_props != NULL)
        {
            UMS_BITARRAY_Free(f_all_rs_cds_props);
        }

        if (f_all_rs_srs_props != NULL)
        {
            UMS_BITARRAY_Free(f_all_rs_srs_props);
        }

        if (f_required_rs_props != NULL)
        {
            UMS_BITARRAY_Free(f_required_rs_props);
        }
    }

    return ret_status;
}

/** Frees bit arrays used when processing the filter for a RT.
 *
 * @retval #UMS_STATUS_OK - bit arrays freed.
 *
 * @retval #UMS_STATUS_FAILED - failed to free bit arrays.
 */
static SYSTEM_STATUS FreeRTPropBitArrays(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    uint32_t idx;

    UMS_BITARRAY_Free(f_all_rt_cds_props);
    UMS_BITARRAY_Free(f_all_rt_srs_props);
    UMS_BITARRAY_Free(f_required_rt_props);

    for (idx = 0u; idx < f_num_rt_ns; idx++)
    {
        UMS_BITARRAY_Free(f_rt_ns_map[idx].properties);
    }

    if (SYSTEM_STATUS_IS_OK(UMS_SV_free(f_rt_ns_map)))
    {
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}

/** Frees bit arrays used when processing the filter for a RS.
 *
 * @retval #UMS_STATUS_OK - bit arrays freed.
 *
 * @retval #UMS_STATUS_FAILED - failed to free bit arrays.
 */
static SYSTEM_STATUS FreeRSPropBitArrays(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    uint32_t idx;

    UMS_BITARRAY_Free(f_all_rs_cds_props);
    UMS_BITARRAY_Free(f_all_rs_srs_props);
    UMS_BITARRAY_Free(f_required_rs_props);

    for (idx = 0u; idx < f_num_rs_ns; idx++)
    {
        UMS_BITARRAY_Free(f_rs_ns_map[idx].properties);

    }

    if (SYSTEM_STATUS_IS_OK(UMS_SV_free(f_rs_ns_map)))
    {
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}

/** Frees a bookings or signups list.
 *
 * @param[in] list - list to free.
 * @param[in] list_name - name of list.
 */
static void FreeList(UMS_CAT_LIST_HANDLE list, const char *list_name)
{
    UMS_DECLARE_FN();

    if (list != UMS_CAT_NULL_LIST_HANDLE)
    {
        const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();

        if (cat_cbs->free_list_cb != NULL)
        {
            if (cat_cbs->free_list_cb(list) != UMS_CAT_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to free %s list", list_name));
            }
        }
    }
}

/** Cleans up the srs_browse_params structure.
 *
 *  @param[in] browse_params - the structure to clean up.
 */
static void ClearBrowseParamsStruct(struct srs_browse_params *browse_params)
{
    if (browse_params->srs_props != NULL)
    {
        UMS_BITARRAY_Free(browse_params->srs_props);

        browse_params->srs_props = NULL;
    }

    if (browse_params->cds_props != NULL)
    {
        UMS_BITARRAY_Free(browse_params->cds_props);

        browse_params->cds_props = NULL;
    }

    browse_params->requested_count = 0u;

    browse_params->starting_index = 0u;
}

/** Cleans up the srs_rec_ids structure.
 *
 *  @param[in] srs_rec_ids - the structure to clean up.
 */
static void CleanUpRecIdsStruct(struct srs_rec_ids *rec_ids)
{
    rec_ids->num = 0u;

    if (rec_ids->ids != NULL)
    {
        (void)UMS_SV_free(rec_ids->ids);

        rec_ids->ids = NULL;
    }

    if (rec_ids->is_signup)
    {
        FreeList(rec_ids->list, "signups");
    }
    else
    {
        FreeList(rec_ids->list, "bookings");
    }

    rec_ids->list = UMS_CAT_NULL_LIST_HANDLE;
}

/** Parses a long unsigned integer
 *
 * @param[in] str - value string
 * @param[out] val - long unsigned value
 *
 * @return upnp error code
 */
static int32_t ParseUint32(const DOMString str, uint32_t *val)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;

    if (*str != (uint8_t)'-')
    {
        if (sscanf((const char *)str, "%u", val) == 1)
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    return upnp_err;
}

/** Parse common Browse Schedule/Task parameters.
 *
 * @param[in] action_request - Browse request xml.
 *
 * @param[in] is_record_task - true if this refers to a recordTask.
 *                             false if this refers to a recordSchedule.
 *
 * @param[out] srs_props - SRS properties corresponding to filter. Caller must
 * free with #UMS_BITARRAY_Free when finished.
 *
 * @param[out] cds_props - CDS properties corresponding to filter. Caller must
 * free with #UMS_BITARRAY_Free when finished.
 *
 * @param[out] starting_index - Starting object index.
 *
 * @param[out] requested_count - Number of objects to return.
 *
 * @return upnp error code
 */
static int32_t ParseBrowseReqParams(SYSTEMUTIL_XML_Node_t action_request,
                                    bool is_record_task,
                                    struct srs_browse_params *browse)

{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    const UMS_String str = NULL;
    struct bit_array *srs_properties = NULL;
    struct bit_array *cds_properties = NULL;
    SYSTEMUTIL_XML_Node_t node;
    UMS_DECLARE_FN();

    node = UMS_IXML_NodeGetChildNode(action_request, U("Filter"));

    /* <Filter> node must exist */
    if (node != NULL)
    {
        str = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

        if (GetPropertyFilters(str,
                               is_record_task,
                               &srs_properties,
                               &cds_properties) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to get property filters"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }
    else
    {
        UMS_LOG_WARN(("<Filter> param not found"));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        node = UMS_IXML_NodeGetChildNode(action_request, U("SortCriteria"));

        /* <SortCriteria> node must exist */
        if (node != NULL)
        {
            str = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

            /* Sort criteria is currently not supported */
            if (str != NULL)
            {
                UMS_LOG_ERROR(("<SortCriteria> not supported: %s",
                               str));
                upnp_err = SRS_E_INVALID_SORT;
            }
        }
        else
        {
            UMS_LOG_ERROR(("<SortCriteria> param not found"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        node = UMS_IXML_NodeGetChildNode(action_request, U("StartingIndex"));

        /* <StartingIndex> node must exist */
        if (node != NULL)
        {
            str = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

            /* text node may not be NULL. */
            if (str != NULL)
            {
                upnp_err = ParseUint32(str, &browse->starting_index);
                if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    UMS_LOG_ERROR(("Invalid <StartingIndex> param: %s",
                                   str));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Invalid <StartingIndex> param (empty)"));
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
            }
        }
        else
        {
            UMS_LOG_ERROR(("<StartingIndex> param not found"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        node = UMS_IXML_NodeGetChildNode(action_request, U("RequestedCount"));

        /* <RequestedCount> node must exist */
        if (node != NULL)
        {
            str = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

            /* text node may not be NULL. */
            if (str != NULL)
            {
                upnp_err = ParseUint32(str, &browse->requested_count);
                if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    UMS_LOG_ERROR(("Invalid <RequestedCount> param: %s",
                                   str));
                }
                else
                {
                    if (browse->requested_count == 0u)
                    {
                        UMS_LOG_ERROR(("Invalid <RequestedCount> param: 0"));
                        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
                    }
                    else
                    {
                        uint32_t max_returnable_results
                            = UMS_GetConfiguration()->srs_options.max_returned_items;

                        if (browse->requested_count > max_returnable_results)
                        {
                            browse->requested_count = max_returnable_results;
                        }

                        browse->srs_props = srs_properties;
                        browse->cds_props = cds_properties;
                    }
                }
            }
            else
            {
                UMS_LOG_ERROR(("Invalid <RequestedCount> param (empty)"));
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
            }
        }
        else
        {
            UMS_LOG_ERROR(("<RequestedCount> param not found"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (srs_properties != NULL)
        {
            UMS_BITARRAY_Free(srs_properties);
        }

        if (cds_properties != NULL)
        {
            UMS_BITARRAY_Free(cds_properties);
        }
    }

    return upnp_err;
}

/** Get the booking id for the specified RecordTaskID.
 *
 * @param[in] rt_id -  RecordTaskID (value extracted from the XML
 *                           request).
 *
 * @param[out] booking_id - Extracted booking id.
 *
 *  @retval true - The record task ID was parsed successfully.
 *
 *  @retval false Supplied argument contains unsupported object ID.
 */
static bool ParseRecordTaskID(const UMS_String rt_id,
                              uint32_t *booking_id)
{
    bool valid_obj_id = true;

    UMS_DECLARE_FN();

    if (sscanf((char *)rt_id, "RT:%08X", booking_id) != 1)
    {
        UMS_LOG_ERROR(("Unrecognised Obj ID %s", rt_id));

        valid_obj_id = false;
    }

    return valid_obj_id;
}

/** Get the record schedule id for the specified RecordScheduleID.
 *
 * @param[in] rs_id -  RecordScheduleID (value extracted from the XML request).
 *
 * @param[out] record_id - Extracted booking or signup id.
 *
 * @param[out] is_signup - True if /p rs_id references a signup
 *                         i.e. RSS:[id] else false.
 *
 *  @retval true - The record schedule ID was parsed successfully.
 *
 *  @retval false Supplied argument contains unsupported object ID.
 */
static bool ParseRecordScheduleID(const UMS_String rs_id,
                                  uint32_t *record_id,
                                  bool *is_signup)
{
    bool valid_obj_id = true;

    UMS_DECLARE_FN();

    if (sscanf((char *)rs_id, "RSS:%08X", record_id) == 1)
    {
        *is_signup = true;
    }
    else if (sscanf((char *)rs_id, "RSE:%08x", record_id) == 1)
    {
        *is_signup = false;
    }
    else
    {
        UMS_LOG_ERROR(("Unrecognised Obj ID %s", rs_id));

        valid_obj_id = false;
    }

    return valid_obj_id;
}

/** Get all current signups.
 *
 * @param[out] signups - structure containing retrieved signups. This must
 *                       be cleaned up after use with #CleanUpRecIdsStruct.
 *
 * @return upnp error code
 */
static int32_t GetAllSignupsIds(struct srs_rec_ids *signups)
{
    const struct UMS_CAT_Callbacks *cat_cbs;
    UMS_CAT_LIST_HANDLE signups_list = UMS_CAT_NULL_LIST_HANDLE;
    uint32_t signups_count = 0u;
    uint32_t *signups_ids = NULL;
    int32_t upnp_err_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    UMS_DECLARE_FN();

    cat_cbs = UMS_SRSS_GetCATCallbacks();

    if (cat_cbs->get_signups_list_cb(&signups_list,
                                     &signups_count) != UMS_CAT_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to get signups list"));
        upnp_err_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        if (signups_count > 0u)
        {
            signups_ids
                = UMS_SV_calloc((size_t)signups_count, sizeof(*signups_ids));

            if (signups_ids == NULL)
            {
                UMS_LOG_ERROR(("Failed to allocate signup array"));
                upnp_err_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                FreeList(signups_list, "signups");
            }
            else
            {
                uint32_t i = 0u;

                for (i = 0u; i < signups_count; i++)
                {
                    if (cat_cbs->get_signup_id_cb(signups_list, i,
                                        &signups_ids[i]) != UMS_CAT_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Failed to get signup id for idx %u", i));
                        upnp_err_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                        FreeList(signups_list, "signups");
                        (void)UMS_SV_free(signups_ids);
                        break;
                    }
                }
            }
        }
    }

    if (upnp_err_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        signups->list = signups_list;
        signups->num = signups_count;
        signups->ids = signups_ids;
        signups->is_signup = true;
    }

    return upnp_err_code;
}

/** Get current bookings.
 *
 * @param[in] filter - controls the type of bookings returned in the list.
 *
 * @param[out] bookings - structure containing retrieved bookings. This must
 *                        be cleaned up after use with #CleanUpRecIdsStruct.
 *
 * @return upnp error code
 */
static int32_t GetFilteredBookingsIds(enum UMS_CAT_BookingsFilter filter,
                                      struct srs_rec_ids *bookings)
{
    const struct UMS_CAT_Callbacks *cat_cbs;
    UMS_CAT_LIST_HANDLE bookings_list = UMS_CAT_NULL_LIST_HANDLE;
    uint32_t bookings_count = 0u;
    uint32_t *bookings_ids = NULL;
    int32_t upnp_err_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    UMS_DECLARE_FN();

    cat_cbs = UMS_SRSS_GetCATCallbacks();

    if (cat_cbs->get_bookings_list_cb(filter,
                                      &bookings_list,
                                      &bookings_count) != UMS_CAT_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to get bookings list"));
        upnp_err_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        if (bookings_count > 0u)
        {
            bookings_ids
                = UMS_SV_calloc((size_t)bookings_count, sizeof(*bookings_ids));

            if (bookings_ids == NULL)
            {
                UMS_LOG_ERROR(("Failed to allocate booking array"));
                upnp_err_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                FreeList(bookings_list, "bookings");
            }
            else
            {
                uint32_t i = 0u;

                for (i = 0u; i < bookings_count; i++)
                {
                    if (cat_cbs->get_booking_id_cb(bookings_list, i,
                                        &bookings_ids[i]) != UMS_CAT_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Failed to get booking ids"));
                        upnp_err_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                        FreeList(bookings_list, "bookings");
                        (void)UMS_SV_free(bookings_ids);
                        break;
                    }
                }
            }
        }
    }

    if (upnp_err_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        bookings->list = bookings_list;
        bookings->num = bookings_count;
        bookings->ids = bookings_ids;
        bookings->is_signup = false;
    }

    return upnp_err_code;
}

/** Get booking ids for the specified RecordScheduleID.
 *
 * @param[in] rs_id - RecordScheduleID.
 *
 * @param[out] bookings_ids - structure containing retrieved booking ids.
 *                            This must be cleaned up after use with
 *                            #CleanUpRecIdsStruct.
 *
 * @return upnp error code
 */
static int32_t GetBookingIds(const UMS_String rs_id,
                             struct srs_rec_ids *bookings_ids)
{
    uint32_t num_bookings = 0u;
    uint32_t *booking_ids = NULL;
    bool rs_id_is_signup = false;
    uint32_t booking_id;
    uint32_t signup_id;
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    uint32_t *bookings;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    UMS_DECLARE_FN();

    if (sscanf((char *)rs_id, "RSE:%08x", &booking_id) == 1)
    {
        bookings = UMS_SV_calloc(1u, sizeof(*bookings));

        if (bookings != NULL)
        {
            *bookings = booking_id;
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            num_bookings = 1u;
            booking_ids = bookings;
            rs_id_is_signup = false;
        }
        else
        {
            UMS_LOG_ERROR(("Failed to allocate booking array"));
        }
    }
    else if (sscanf((char *)rs_id, "RSS:%08X", &signup_id) == 1)
    {
        SYSTEM_STATUS status;
        struct UMS_CAT_Signup_Bookings signup;

        status = cat_cbs->get_bookings_in_signup_cb(signup_id, &signup);

        if (status == UMS_CAT_STATUS_OK)
        {
            rs_id_is_signup = true;

            if (signup.n_bookings == 0u)
            {
                num_bookings = 0u;
                booking_ids = NULL;
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
            else
            {
                bookings = UMS_SV_calloc((size_t)signup.n_bookings, sizeof(*bookings));

                if (bookings != NULL)
                {
                    memcpy(bookings,
                           signup.booking_ids,
                          ((size_t)signup.n_bookings * sizeof(*signup.booking_ids)));
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                    num_bookings = signup.n_bookings;
                    booking_ids = bookings;
                }
                else
                {
                    UMS_LOG_ERROR(("Failed to allocate booking array"));
                }

                if (cat_cbs->free_bookings_in_signup_cb(&signup) != UMS_CAT_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Failed to free bookings in signup"));
                }
            }
        }
        else
        {
            if (status == UMS_CAT_STATUS_SIGNUP_NOT_FOUND)
            {
                UMS_LOG_WARN(("Get bookings in signup - signup %u not found",
                               signup_id));
                upnp_error_code = SRS_E_INVALID_RS;
            }
            else
            {
                UMS_LOG_ERROR(("Get bookings in signup failed"));
            }
        }
    }
    else
    {
        upnp_error_code = SRS_E_INVALID_RS;
        UMS_LOG_ERROR(("Invalid id %s", rs_id));
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        bookings_ids->list = UMS_CAT_NULL_LIST_HANDLE;
        bookings_ids->num = num_bookings;
        bookings_ids->ids = booking_ids;
        bookings_ids->is_signup = rs_id_is_signup;
    }

    return upnp_error_code;
}

/** Sets bits in appropriate bit arrays for supported properties.
 *
 *  This function goes through each supported property and sets a property bit
 *  in the corresponding namespace bit array and also in the appropriate all
 *  properties bit array.
 *
 *  @param[in] all_props_str - CSV list of supported properties.
 *  @param[in] is_record_task - true if this refers to a recordTask.
 *                              false if this refers to a recordSchedule.
 *  @param[in] ns_map - namespace map
 *  @param[in] num_ns - number of entries in namespace map.
 *  @retval UMS_STATUS_OK - parsed properties ok.
 *  @retval UMS_STATUS_FAILED - failed to parse properties.
 */
static SYSTEM_STATUS ProcessSupportedProperties(const UMS_String all_props_str,
                                                bool is_record_task,
                                                const struct ns_map *ns_map,
                                                uint32_t num_ns)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEM_STATUS status;
    uint32_t idx;
    struct ums_csv_iterator *iter;
    UMS_DECLARE_FN();

    if (UMS_CSVIteratorCreate(all_props_str, &iter) == UMS_STATUS_OK)
    {
        UMS_String prop_str;

        status = UMS_CSVIteratorNext(iter, &prop_str);

        while (status == UMS_STATUS_OK)
        {
            for (idx = 0u; idx < num_ns; idx++)
            {
                if (ustrncmp(ns_map[idx].ns_name,
                             prop_str,
                             strlen((char *)ns_map[idx].ns_name)) == 0)
                {
                    /* All SRS properties must begin with the srs namespace */
                    if (ustrncmp(prop_str, "srs:", 4u) == 0)
                    {
                        enum ums_srs_property srs_prop;

                        srs_prop = UMS_SRSS_PROP_GetSrsProp(prop_str);

                        if (srs_prop != UMS_PROP_SRS_UNDEF)
                        {
                            UMS_BITARRAY_SetBit(ns_map[idx].properties,
                                                (uint32_t)srs_prop);

                            UMS_BITARRAY_SetBit(GetAllSrsPropsBitArr(is_record_task),
                                                (uint32_t)srs_prop);
                        }
                        else
                        {
                            /* The following properties don't have a corresponding
                             * enum and have explicit handling, so this is not
                             * an error.
                             */
                            if (ustrcmp(prop_str, "srs:@id") == 0)
                            {
                                /* Not an error */
                            }
                            else if (ustrcmp(prop_str, "srs:cdsReference@link") == 0)
                            {
                                /* Not an error */
                            }
                            else if (ustrcmp(prop_str, "srs:recordedCDSObjectID@link") == 0)
                            {
                                /* Not an error */
                            }
                            else
                            {
                                UMS_LOG_ERROR(("Unrecognised SRS prop %s", prop_str));
                            }
                        }
                    }
                    else
                    {
                        uint32_t prop_id;

                        /* Wasn't a SRS property so try converting to a CDS property */
                        prop_id = UMS_CDSS_GetCDSPropId(prop_str);

                        if (prop_id != UMS_PROP_UNDEFINED_ID)
                        {
                            UMS_BITARRAY_SetBit(ns_map[idx].properties,
                                                (uint32_t)prop_id);

                            UMS_BITARRAY_SetBit(GetAllCDSPropsBitArr(is_record_task),
                                                (uint32_t)prop_id);
                        }
                        else
                        {
                            /* For some properties such as @id and
                             * @type, we don't define properties as
                             * we automatically add these so we end
                             * up here. */
                            UMS_LOG_INFO(("Unrecognised property %s", prop_str));
                        }
                    }
                    break;
                }
            }

            if (idx == num_ns)
            {
                UMS_LOG_ERROR(("No match for name space of property %s", prop_str));
            }

            status = UMS_CSVIteratorNext(iter, &prop_str);
        }
        (void)UMS_CSVIteratorDestroy(iter);
        ret_status = UMS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("Failed to create iterator"));
    }

    return ret_status;
}

/** Add bookings/signups and all requested properties to the SRS document.
 *
 * @param[in] starting_index - Offset within the signups/bookings list.
 *
 * @param[in] requested_count - Number of elements to add.
 *
 * @param[in] rs_ids - Structure containing list with current signups
 *                     or bookings identifiers.
 *
 * @param[in] browse - Structure containing browse parameters.
 *
 * @param[out] num_added - Number of objects returned in <Result>.
 *
 * @param[out] srs_doc - The SRS doccument to add the data.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - All elements added successfully.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED or other - Operation failed.
 */
static int32_t AddRSToSRSdoc(uint32_t starting_index,
                             uint32_t requested_count,
                             const struct srs_rec_ids *rs_ids,
                             const struct srs_browse_params *browse,
                             uint32_t *num_added,
                             SYSTEMUTIL_XML_Document_t srs_doc)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t i;

    UMS_DECLARE_FN();

    (*num_added) = 0u;

    for (i = starting_index; (i < rs_ids->num) && (requested_count != 0u); i++)
    {
        SYSTEMUTIL_XML_Element_t item = NULL;
        char rs_id[UMS_SRS_OBJ_ID_BUFF_LEN];
        struct cds_locator cds_lctr;

        if (UMS_SRSS_GetRecordScheduleID(rs_ids->ids[i],
                                         rs_ids->is_signup,
                                         rs_id,
                                         sizeof(rs_id)) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_SRSS_GetRecordScheduleID failed"));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else if (UMS_SRSS_XML_AddBooking(srs_doc,
                                         (UMS_String)rs_id,
                                         &item) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to add booking"));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            upnp_error_code = AddRSPropsToSRSdoc(item,
                                                 rs_ids->list,
                                                 rs_ids->ids[i],
                                                 rs_ids->is_signup,
                                                 browse->srs_props,
                                                 &cds_lctr);

            if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                if (AddRSCDSProperties(item, &cds_lctr, browse->cds_props)
                        != UMS_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Failed to add CDS properties"));
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }

                if (cds_lctr.locator != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    (void)SYSTEMLOCATOR_Delete(cds_lctr.locator);
                }
            }
        }

        if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            break;
        }

        (*num_added)++;
        requested_count--;
    }

    return upnp_error_code;
}

/** Add bookings and all requested properties to the SRS document.
 *
 * @param[in] starting_index - Offset within the bookings list.
 *
 * @param[in] requested_count - Number of elements list to add.
 *
 * @param[in] rs_ids - Structure containing list with current bookings
 *                     identifiers.
 *
 * @param[in] browse - Structure containing browse parameters.
 *
 * @param[out] num_added - Number of objects returned in <Result>.
 *
 * @param[out] srs_doc - The SRS doccument to add the data.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - All elements added successfully.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED or other - Operation failed.
 */
static int32_t AddRTToSRSdoc(uint32_t starting_index,
                             uint32_t requested_count,
                             const struct srs_rec_ids *rt_ids,
                             const struct srs_browse_params *browse,
                             uint32_t *num_added,
                             SYSTEMUTIL_XML_Document_t srs_doc)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t i;

    UMS_DECLARE_FN();

    (*num_added) = 0u;

    for (i = starting_index; (i < rt_ids->num) && (requested_count != 0u); i++)
    {
        SYSTEMUTIL_XML_Element_t item = NULL;
        char rt_id[UMS_SRS_OBJ_ID_BUFF_LEN];

        if (UMS_SRSS_GetRecordTaskID(rt_ids->ids[i],
                                     rt_id,
                                     sizeof(rt_id))
                                     != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_SRSS_GetRecordTaskID failed"));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else if (UMS_SRSS_XML_AddBooking(srs_doc,
                                         (UMS_String)rt_id,
                                         &item) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to add booking"));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            upnp_error_code = AddRTPropsToSRSdoc(item,
                                                 rt_ids->list,
                                                 rt_ids->ids[i],
                                                 browse->srs_props,
                                                 browse->cds_props);

            if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                /* If the RecordScheduleID specified a signup
                 * i.e. RSS:[id] that did not exist then this will
                 * have been caught earlier on by GetBookingIds.
                 *
                 * So at this point we either have an explicit
                 * booking i.e. RSE:[id] or a valid signup that has
                 * been mapped to a set of bookings. If the signup
                 * id was valid but there was a problem with the
                 * associated booking ids then this is an internal
                 * error and so SSM_UPNP_SOAP_E_ACTION_FAILED should
                 * be returned.
                 */
                if (upnp_error_code == SRS_E_INVALID_RT)
                {
                    if (rt_ids->is_signup == true)
                    {
                        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                    else
                    {
                        /* booking was specified via RecordScheduleID
                         * so return appropriate code. */
                        upnp_error_code = SRS_E_INVALID_RS;
                    }
                }
            }
            (*num_added)++;
        }

        if ((upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            || ((*num_added) == browse->requested_count))
        {
            break;
        }
    }

    return upnp_error_code;
}

/** Creates the SRS document needed to format GetRecordTask response.
 *
 * @param[in] rt_id - RecordTaskID.
 *
 * @param[in] booking_id - booking id of RecordTask.
 *
 * @param[in] srs_props - bit array of SRS properties to add.
 *
 * @param[in] cds_props - bit array of CDS properties to add.
 *
 * @param[out] srs_doc - SRS doc containing details of requested
 *                       RecordTask. This must be freed after use.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - Document created successfully.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED - Failed to format response.
 *
 * @retval SRS_E_INVALID_RT - Specified booking does not exist.
 */
static int32_t CreateGetTaskSRSdoc(const UMS_String rt_id,
                                   uint32_t booking_id,
                                   const struct bit_array *srs_props,
                                   struct bit_array *cds_props,
                                   SYSTEMUTIL_XML_Document_t *srs_doc)
{
    SYSTEMUTIL_XML_Element_t item;
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;

    UMS_DECLARE_FN();

    if (UMS_SRSS_XML_Create(srs_doc) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to create SRS doc"));
    }
    else if (UMS_SRSS_XML_AddBooking(*srs_doc,
                                     rt_id,
                                     &item) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to add booking"));
    }
    else
    {
        upnp_error_code = AddRTPropsToSRSdoc(item,
                                             UMS_CAT_NULL_LIST_HANDLE,
                                             booking_id,
                                             srs_props,
                                             cds_props);
    }

    return upnp_error_code;
}

/** Creates the SRS document needed to format GetRecordSchedule response.
 *
 * @param[in] rs_id - RecordScheduleID.
 *
 * @param[in] record_id - booking or signup id of RecordTask.
 *
 * @param[in] srs_props - bit array of SRS properties to add.
 *
 * @param[in] cds_props - bit array of CDS properties to add.
 *
 * @param[out] srs_doc - SRS doc containing details of requested
 *                       RecordSchedule. This must be freed after use.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - Document created successfully.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED - Failed to format response.
 *
 * @retval SRS_E_INVALID_RS - Specified booking/signup does not exist.
 */
static int32_t CreateGetScheduleSRSdoc(const UMS_String rs_id,
                                       uint32_t record_id,
                                       const struct bit_array *srs_props,
                                       struct bit_array *cds_props,
                                       bool is_signup,
                                       SYSTEMUTIL_XML_Document_t *srs_doc)
{
    SYSTEMUTIL_XML_Element_t item;
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;

    UMS_DECLARE_FN();

    if (UMS_SRSS_XML_Create(srs_doc) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to create SRS doc"));
    }
    else if (UMS_SRSS_XML_AddBooking(*srs_doc,
                                     rs_id,
                                     &item) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to add booking"));
    }
    else
    {
        struct cds_locator cds_lctr;

        upnp_error_code = AddRSPropsToSRSdoc(item,
                                             UMS_CAT_NULL_LIST_HANDLE,
                                             record_id,
                                             is_signup,
                                             srs_props,
                                             &cds_lctr);

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            if (AddRSCDSProperties(item, &cds_lctr, cds_props) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to add CDS properties"));
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }

            if (cds_lctr.locator != SYSTEMLOCATOR_NULL_HANDLE)
            {
                (void)SYSTEMLOCATOR_Delete(cds_lctr.locator);
            }
        }
    }

    return upnp_error_code;
}

/** Formats the GetRecordTaskResponse/GetRecordScheduleResponse XML doc.
 *
 * @param[in] response - SSM response node.
 *
 * @param[in] is_record_task - true for recordTask, false for recordSchedule.
 *
 * @param[in] namespace - Namespace for the response document,
 * including version.
 *
 * @param[in] update_id - value of StateUpdateID.
 *
 * @param[in] srs_doc - SRS doc containing details of requested
 * RecordTask. This document is freed by this function call (on error
 * and success).
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - successfully formatted response.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED - failed to format response.
 */
static int32_t FormatGetRecTaskSchResponse(SYSTEMUTIL_XML_Node_t response,
                                           bool is_record_task,
                                           const UMS_String namespace,
                                           uint32_t update_id,
                                           SYSTEMUTIL_XML_Document_t srs_doc)
{
    SYSTEMUTIL_XML_Element_t resp_ele;
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEM_STATUS st;
    const UMS_String action_name;
    UMS_DECLARE_FN();

    if (is_record_task)
    {
        action_name = U("u:GetRecordTaskResponse");
    }
    else
    {
        action_name = U("u:GetRecordScheduleResponse");
    }

    st = UMS_IXML_AppendNewChildElementNS(response,
                                          action_name,
                                          U("xmlns:u"),
                                          namespace,
                                          &resp_ele);

    if (!SYSTEM_STATUS_IS_OK(st))
    {
        UMS_LOG_ERROR(("Failed to create %s element", action_name));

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
        else
        {
            st = UMS_IXML_AppendChildElementAndTextNode(resp_node,
                                                        U("Result"),
                                                        result_string,
                                                        NULL);

            /* Free the UMS_String now. This potentially avoids
             * fragmentation caused by allocating strings for the
             * UpdateID after result_string. */
            UMS_IXML_FreeUMS_String(result_string);

            if (!SYSTEM_STATUS_IS_OK(st))
            {
                UMS_LOG_ERROR(("Failed to create <Result> element"));
            }
            else
            {
                st = UMS_IXML_AppendChildElementAndTextNodeUInt(resp_node,
                                                                U("UpdateID"),
                                                                update_id,
                                                                NULL);
                if (SYSTEM_STATUS_IS_OK(st))
                {
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                }
            }
        }
    }

    return upnp_error_code;
}

/** Prepares the response for GetRecordTask/GetRecordSchedule request.
 *
 * @param[in] rx_id - RecordScheduleID or RecordTaskID.
 *
 * @param[in] namespace - The namespace extracted from the request.
 *
 * @param[in] is_record_task - True for recordTask, false for recordSchedule.
 *
 * @param[in] request - SSM request node.
 *
 * @param[in] response - SSM response node.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - The response document was created
 *                                          successfully.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED or other - Failed to create the
 *                                                  response document.
 */
static int32_t PrepareGetResponse(const UMS_String rx_id,
                                  const UMS_String ns,
                                  bool is_record_task,
                                  SYSTEMUTIL_XML_Node_t request,
                                  SYSTEMUTIL_XML_Node_t response)
{
    SYSTEMUTIL_XML_Document_t srs_doc = NULL;
    const UMS_String filter;
    struct bit_array *srs_props = NULL;
    struct bit_array *cds_props = NULL;
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    UMS_DECLARE_FN();

    filter = UMS_IXML_NodeGetChildElementValue(request, U("Filter"));

    if (GetPropertyFilters(filter,
                           is_record_task,
                           &srs_props,
                           &cds_props) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to get RecordSchedule filters"));
        upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }
    else
    {
        const struct UMS_Configuration *cfg = UMS_GetConfiguration();
        uint32_t retries_left = cfg->srs_options.max_action_attempts;
        uint32_t retry_interval = cfg->srs_options.action_retry_interval;
        uint32_t current_update_id  = 0u;
        uint32_t original_update_id = 0u;

        while ((retries_left > 0u)
                && (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS))
        {
            uint32_t record_id = 0u;

            original_update_id = UMS_SRSS_ST_GetUpdateID();

            if (is_record_task)
            {
                if (ParseRecordTaskID(rx_id, &record_id))
                {
                    upnp_error_code = CreateGetTaskSRSdoc(rx_id,
                                                          record_id,
                                                          srs_props,
                                                          cds_props,
                                                          &srs_doc);
                }
                else
                {
                    upnp_error_code = SRS_E_INVALID_RT;
                }
            }
            else
            {
                bool is_signup = false;
                if (ParseRecordScheduleID(rx_id, &record_id, &is_signup))
                {
                    upnp_error_code = CreateGetScheduleSRSdoc(rx_id,
                                                              record_id,
                                                              srs_props,
                                                              cds_props,
                                                              is_signup,
                                                              &srs_doc);
                }
                else
                {
                    upnp_error_code = SRS_E_INVALID_RS;
                }
            }

            current_update_id = UMS_SRSS_ST_GetUpdateID();

            retries_left--;

            if (original_update_id != current_update_id)
            {
                UMS_LOG_WARN(("Contents changed while forming Get response, "
                              "retries left: %u, delay before retry: %u mS",
                              retries_left, retry_interval));

                (void)UMS_milliSecSleep(retry_interval);
            }
            else
            {
                break;
            }
        }

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            /* check we haven't had a catalogue update while adding
             * the SRS or CDS properties. */
            if (current_update_id != original_update_id)
            {
                UMS_LOG_ERROR(("Update id has changed"));
                upnp_error_code = SRS_E_CANNOT_PROCESS;
            }
            else
            {
                /* This also frees srs_doc */
                upnp_error_code = FormatGetRecTaskSchResponse(
                                                  response,
                                                  is_record_task,
                                                  ns,
                                                  current_update_id,
                                                  srs_doc);
                srs_doc = NULL;
            }
        }

        UMS_BITARRAY_Free(srs_props);
        UMS_BITARRAY_Free(cds_props);

        if (srs_doc != NULL)
        {
            SYSTEMUTIL_XML_Document_free(srs_doc);
        }
    }

    return upnp_error_code;
}

/** Creates the SRS document needed to format BrowseRecordTask response.
 *
 * @param[in] rs_id - RecordScheduleID.
 *
 * @param[in] browse - Structure containing browse parameters.
 *
 * @param[out] number_returned - Number of objects returned in <Result>.
 *
 * @param[out] total_matches - Total number of available objects.
 *
 * @param[out] srs_doc - SRS doc containing all requested details.
 *                       This must be freed after use.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - Document created successfully.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED - Failed to format response.
 *
 * @retval SRS_E_INVALID_RS - Specified booking/signup does not exist.
 */
static int32_t CreateBrowseTaskSRSdoc(const UMS_String rs_id,
                                      const struct srs_browse_params *browse,
                                      uint32_t *number_returned,
                                      uint32_t *total_matches,
                                      SYSTEMUTIL_XML_Document_t *srs_doc)
{
    struct srs_rec_ids bookings = {UMS_CAT_NULL_LIST_HANDLE, 0u, NULL, false};
    int32_t upnp_error_code;

    UMS_DECLARE_FN();

    if (rs_id != NULL)
    {
        upnp_error_code = GetBookingIds(rs_id, &bookings);
    }
    else
    {
        upnp_error_code = GetFilteredBookingsIds(UMS_CAT_BF_ALL_BOOKINGS,
                                                &bookings);
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_XML_Create(srs_doc) != UMS_STATUS_OK)
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;

            UMS_LOG_ERROR(("Failed to create SRS doc"));
        }
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {

        if ((browse->starting_index >= bookings.num)
                && (bookings.num != 0u))
        {
            /* Request is past the end of our bookings list.
             * Just return 0 results like we do for a CDS browse. */
            CleanUpRecIdsStruct(&bookings);
        }

        if (bookings.num == 0u)
        {
            UMS_LOG_INFO(("Empty document created"));

            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
        else
        {
            upnp_error_code = AddRTToSRSdoc(browse->starting_index,
                                            browse->requested_count,
                                            &bookings,
                                            browse,
                                            number_returned,
                                            *srs_doc);
        }
    }

    *total_matches = bookings.num;

    CleanUpRecIdsStruct(&bookings);

    return upnp_error_code;
}

/** Creates the SRS document needed to format BrowseRecordSchedules response.
 *
 * @param[in] browse - Structure containing browse parameters.
 *
 * @param[out] number_returned - Number of objects returned in <Result>.
 *
 * @param[out] total_matches - Total number of available objects.
 *
 * @param[out] srs_doc - SRS doc containing all requested details.
 *                       This must be freed after use.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - Document created successfully.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED or other - Failed to create
 *                                                  the document.
 */
static int32_t CreateBrowseSchedulesSRSdoc(const struct srs_browse_params *browse,
                                           uint32_t *number_returned,
                                           uint32_t *total_matches,
                                           SYSTEMUTIL_XML_Document_t *srs_doc)
{
    uint32_t added_signups_num = 0u;
    struct srs_rec_ids bookings = {UMS_CAT_NULL_LIST_HANDLE, 0u, NULL, false};
    uint32_t added_bookings_num = 0u;
    struct srs_rec_ids signups  = {UMS_CAT_NULL_LIST_HANDLE, 0u, NULL, false};
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    UMS_DECLARE_FN();

    upnp_error_code = GetAllSignupsIds(&signups);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code
            = GetFilteredBookingsIds(UMS_CAT_BF_BOOKINGS_NOT_IN_SIGNUP,
                                     &bookings);
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_XML_Create(srs_doc) != UMS_STATUS_OK)
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;

            UMS_LOG_ERROR(("Failed to create SRS doc"));
        }
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        uint32_t signups_start_idx  = 0u;
        uint32_t bookings_start_idx = 0u;

        *total_matches = bookings.num + signups.num;

        if ((*total_matches != 0u)
                && (browse->starting_index >= *total_matches))
        {
            /* Request is past the end of our bookings list. Just
             * return 0 results like we do for a CDS browse.
             */
            UMS_LOG_INFO(("Empty document created"));
        }
        else
        {
            /* the single results list is made up of two separate lists:
             * signups and bookings. So we need to map the starting index so
             * we start at the correct place in one of the lists. */
            if (browse->starting_index < signups.num)
            {
                signups_start_idx = browse->starting_index;
            }
            else
            {
                /* must be in bookings list */
                signups_start_idx = signups.num;
                bookings_start_idx = browse->starting_index - signups.num;
            }

            upnp_error_code = AddRSToSRSdoc(signups_start_idx,
                                            browse->requested_count,
                                            &signups,
                                            browse,
                                            &added_signups_num,
                                            *srs_doc);

            if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                uint32_t bookings_requested_count
                    = browse->requested_count - added_signups_num;

                upnp_error_code = AddRSToSRSdoc(bookings_start_idx,
                                                bookings_requested_count,
                                                &bookings,
                                                browse,
                                                &added_bookings_num,
                                                *srs_doc);
            }
        }
    }

    *number_returned = added_signups_num + added_bookings_num;

    CleanUpRecIdsStruct(&signups);
    CleanUpRecIdsStruct(&bookings);

    return upnp_error_code;
}

/** Formats the BrowseRecordTasksResponse or the BrowseRecordSchedulesResponse
 *  XML doc.
 *
 * @param[in] response - SSM response node.
 *
 * @param[in] browse_record_tasks - True to format BrowseRecordTasksResponse,
 * false to format BrowseRecordSchedulesResponse.
 *
 * @param[in] namespace - Namespace for the response document,
 * including version.
 *
 * @param[in] update_id - Value of StateUpdateID.
 *
 * @param[in] number_returned - Number of objects returned in <Result>.
 *
 * @param[in] total_matches - Total number of available objects.
 *
 * @param[in] srs_doc - SRS doc containing details of requested RecordTask.
 * This document will be freed by this function (on error and success).
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - Successfully formatted response.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED or other - Failed to create
 *                                                  the document.
 */
static int32_t FormatBrowseRecTasksSchResponse(SYSTEMUTIL_XML_Node_t response,
                                               bool browse_record_tasks,
                                               const UMS_String namespace,
                                               uint32_t update_id,
                                               uint32_t number_returned,
                                               uint32_t total_matches,
                                               SYSTEMUTIL_XML_Document_t srs_doc)
{
    SYSTEMUTIL_XML_Element_t resp_ele;
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    const UMS_String action_name;
    SYSTEM_STATUS st;

    UMS_DECLARE_FN();

    if (browse_record_tasks)
    {
        action_name = U("u:BrowseRecordTasksResponse");
    }
    else
    {
        action_name = U("u:BrowseRecordSchedulesResponse");
    }

    st = UMS_IXML_AppendNewChildElementNS(response,
                                          action_name,
                                          U("xmlns:u"),
                                          namespace,
                                          &resp_ele);
    if (!SYSTEM_STATUS_IS_OK(st))
    {
        UMS_LOG_ERROR(("Failed to create <%s> element", action_name));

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
        else
        {
            st = UMS_IXML_AppendChildElementAndTextNode(resp_node,
                                                        U("Result"),
                                                        result_string,
                                                        NULL);

            /* Free the UMS_String now. This potentially avoids
             * fragmentation caused by allocating strings for the
             * uint elements after result_string. */
            UMS_IXML_FreeUMS_String(result_string);

            if (!SYSTEM_STATUS_IS_OK(st))
            {
                UMS_LOG_ERROR(("Failed to create <Result> element"));
            }
            else
            {
                st = UMS_IXML_AppendChildElementAndTextNodeUInt(resp_node,
                                                                U("NumberReturned"),
                                                                number_returned,
                                                                NULL);

                if (SYSTEM_STATUS_IS_OK(st))
                {
                    st = UMS_IXML_AppendChildElementAndTextNodeUInt(resp_node,
                                                                    U("TotalMatches"),
                                                                    total_matches,
                                                                    NULL);

                    if (SYSTEM_STATUS_IS_OK(st))
                    {
                        st = UMS_IXML_AppendChildElementAndTextNodeUInt(resp_node,
                                                                        U("UpdateID"),
                                                                        update_id,
                                                                        NULL);

                        if (SYSTEM_STATUS_IS_OK(st))
                        {
                            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                        }
                    }
                }
            }
        }
    }

    return upnp_error_code;
}

/** Prepares the response for BrowseRecordTask/BrowseRecordSchedule request.
 *
 * @param[in] rx_id - RecordScheduleID or RecordTaskID.
 *
 * @param[in] namespace - The namespace extracted from the request.
 *
 * @param[in] browse_record_tasks - True for BrowseRecordTask, false
 *                                  BrowseRecordSchedule request.
 *
 * @param[in] request - SSM request node.
 *
 * @param[in] response - SSM response node.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - The response document was created
 *                                          successfully.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED or other - Failed to create the
 *                                                  response document.
 */
static int32_t PrepareBrowseResponse(const UMS_String rx_id,
                                     const UMS_String ns,
                                     bool browse_record_tasks,
                                     SYSTEMUTIL_XML_Node_t request,
                                     SYSTEMUTIL_XML_Node_t response)
{
    SYSTEMUTIL_XML_Document_t srs_doc = NULL;
    struct srs_browse_params browse = { 0u };
    uint32_t number_returned = 0u;
    uint32_t total_matches = 0u;
    int32_t upnp_error_code;

    UMS_DECLARE_FN();

    upnp_error_code = ParseBrowseReqParams(request, browse_record_tasks, &browse);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const struct UMS_Configuration *cfg = UMS_GetConfiguration();
        uint32_t retries_left = cfg->srs_options.max_action_attempts;
        uint32_t retry_interval = cfg->srs_options.action_retry_interval;
        uint32_t current_update_id  = 0u;
        uint32_t original_update_id = 0u;

        while ((retries_left > 0u)
                && (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS))
        {
            original_update_id = UMS_SRSS_ST_GetUpdateID();

            if (browse_record_tasks)
            {
                upnp_error_code = CreateBrowseTaskSRSdoc(rx_id,
                                                         &browse,
                                                         &number_returned,
                                                         &total_matches,
                                                         &srs_doc);
            }
            else
            {
                upnp_error_code = CreateBrowseSchedulesSRSdoc(&browse,
                                                              &number_returned,
                                                              &total_matches,
                                                              &srs_doc);
            }

            current_update_id = UMS_SRSS_ST_GetUpdateID();

            retries_left--;

            if (original_update_id != current_update_id)
            {
                UMS_LOG_WARN(("Contents changed while forming Browse response, "
                              "retries left: %u, delay before retry: %u mS",
                              retries_left, retry_interval));

                (void)UMS_milliSecSleep(retry_interval);
            }
            else
            {
                break;
            }
        }

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            if (original_update_id != current_update_id)
            {
                UMS_LOG_ERROR(("Update id has changed"));
                upnp_error_code = SRS_E_CANNOT_PROCESS;
            }
            else
            {
                /* This function frees srs_doc */
                upnp_error_code = FormatBrowseRecTasksSchResponse(
                                                  response,
                                                  browse_record_tasks,
                                                  ns,
                                                  current_update_id,
                                                  number_returned,
                                                  total_matches,
                                                  srs_doc);

                srs_doc = NULL;
            }
        }

        ClearBrowseParamsStruct(&browse);

        if (srs_doc != NULL)
        {
            SYSTEMUTIL_XML_Document_free(srs_doc);
        }
    }

    return upnp_error_code;
}

/** Froms a CSV list of SRS properties from an array of SRS properties
 *
 * @param[in] properties_array - Array of SRS properties
 *
 * @param[in] num_of_properties - number of properties in properties_array
 *
 * @retval const UMS_String - Pointer to the CSV string if successful
 *
 * @retval NULL - Failed to create the CSV string.
 *
 */
static const UMS_String FormPropCSVFromArray(enum ums_srs_property *properties_array,
                                             uint32_t num_of_properties)
{
    uint32_t mem_size = 0u;
    const UMS_String prop_ele = NULL;
    const UMS_String prop_attr = NULL;
    UMS_String csv_str = NULL;
    uint32_t indx = 0u;
    SYSTEM_STATUS status = UMS_SRS_STATUS_OK;

    for(indx = 0u; ((indx<num_of_properties) && (status == UMS_SRS_STATUS_OK));
        indx++)
    {
        prop_ele = NULL;
        prop_attr = NULL;

        UMS_SRSS_PROP_GetElAttr(properties_array[indx], &prop_ele, &prop_attr);

        if (prop_ele == NULL)
        {
            status = UMS_SRS_STATUS_FAILED;
        }
        else
        {
            mem_size+=ustrlen(prop_ele);
            if (NULL != prop_attr)
            {
                mem_size+=ustrlen(prop_attr);
                mem_size+=1; /* One byte for "@" after the property name */
            }
        }
    }

    if (status == UMS_SRS_STATUS_OK)
    {
        /* Accomodate a "," as a seperator and NULL terminator */
        mem_size = (mem_size + num_of_properties) + 1u;

        csv_str = UMS_SV_calloc(1, mem_size);
        if (NULL != csv_str)
        {
            for(indx = 0u; ((indx<num_of_properties) && (status == UMS_SRS_STATUS_OK));
                indx++)
            {
                prop_ele = NULL;
                prop_attr = NULL;

                UMS_SRSS_PROP_GetElAttr(properties_array[indx], &prop_ele, &prop_attr);

                if (prop_ele == NULL)
                {
                    status = UMS_SRS_STATUS_FAILED;
                }
                else
                {
                    (void)ustrcat(csv_str, prop_ele);
                    if (NULL != prop_attr)
                    {
                        (void)ustrcat(csv_str, "@");
                        (void)ustrcat(csv_str, prop_attr);
                    }
                }
                (void)ustrcat(csv_str, ",");
            }

            if (status == UMS_SRS_STATUS_OK)
            {
                /* Replace the last ',' with NULL terminator */
                csv_str[mem_size-2u] = (uint8_t)'\0';
            }
            else
            {
                (void)UMS_SV_free(csv_str);
                csv_str = NULL;
            }
        }
    }

    return csv_str;
}

/** Prepares the result XML for the action SRS:X_NDS_GetUpdatablePropertyList
 *
 * @param[in] response - response XML document
 *
 * @param[in] namespace - namespace to be used in response doc.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_SUCCESS - The response document was created
 *                                          successfully.
 *
 * @retval SSM_UPNP_SOAP_E_ACTION_FAILED or other - Failed to create the
 *                                                  response document.
 *
 */
static int32_t PrepareUpdatablePropsResponse(SYSTEMUTIL_XML_Node_t response,
                                             const UMS_String namespace)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    enum ums_srs_property *properties_array = NULL;
    uint32_t num_of_properties = 0u;
    SYSTEM_STATUS status;
    const UMS_String result_str = NULL;
    SYSTEMUTIL_XML_Element_t response_node;

    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();

    UMS_DECLARE_FN();

    if (NULL != cat_cbs->get_updatable_props_cb)
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        status = cat_cbs->get_updatable_props_cb(&properties_array, &num_of_properties);

        if ((status == UMS_CAT_STATUS_OK) && (num_of_properties > 0))
        {
            result_str = FormPropCSVFromArray(properties_array, num_of_properties);

            if (NULL == result_str)
            {
                status = UMS_CAT_STATUS_FAILED;
            }
        }

        if (status == UMS_CAT_STATUS_OK)
        {
            status = UMS_IXML_AppendNewChildElementNS(response,
                                                      U("u:X_NDS_GetUpdatablePropertyListResponse"),
                                                      U("xmlns:u"),
                                                      namespace,
                                                      &response_node);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add response node", status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                                  (SYSTEMUTIL_XML_Node_t)response_node,
                                                  U("PropertyList"),
                                                  result_str,
                                                  NULL)))
            {
                UMS_LOG_ERROR(("Failed to create PropertyList element"));
                (void)SYSTEMUTIL_XML_Node_removeChild(response,
                                          (SYSTEMUTIL_XML_Node_t)response_node,
                                          (SYSTEMUTIL_XML_Node_t *)&response_node);
                SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)response_node);
            }
            else
            {
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
        }

        if (NULL != result_str)
        {
            (void)UMS_SV_free((void *)result_str);
        }
    }

    return upnp_err;
}


/** Frees property strings allocated on parsing UpdateObject request.
 *
 * @param[in] upd_list_size - size of the input array
 * @param[in] update - the array of updates
 *
 * @return upnp error code
 */
static void freeUpdateListStrings(uint32_t upd_list_size,
                                  struct UMS_CAT_Sch_Update update[])
{
    uint32_t i;

    for (i = 0u; i < upd_list_size; i++)
    {
        if (update[i].curr_tv.val != NULL)
        {
            (void)UMS_SV_free(update[i].curr_tv.val);
            update[i].curr_tv.val = NULL;
        }

        if (update[i].new_tv.val != NULL)
        {
            (void)UMS_SV_free(update[i].new_tv.val);
            update[i].new_tv.val = NULL;
        }
    }
}

/** Parses input XML to a property group property id and value string.
 *
 * NOTE : This function does not currently work with attributes.
 *
 * @param[in] xml - Property XML, e.g. <elem>Value</elem>
 * @param[out] tv - contains property id and value
 * @return upnp error code
 */
static int32_t parseProperty(const UMS_String xml,
                             struct UMS_CAT_Obj_Tag_Value *tv)
{
    int32_t upnp_err = SRS_E_BAD_METADATA;
    SYSTEMUTIL_XML_Document_t prop_doc = NULL;

    UMS_DECLARE_FN();

    if (xml[0] == (uint8_t)'\0')
    {
        tv->val = NULL;
        tv->ums_srs_prop_id = UMS_PROP_SRS_UNDEF;
    }
    else if (!SYSTEM_STATUS_IS_OK(
                    UMS_IXML_ParseBuffer(xml, &prop_doc)))
    {
        UMS_LOG_ERROR(("Failed to parse \"%s\"", xml));
    }
    else
    {
        SYSTEMUTIL_XML_NodeList_t nl;

        nl = SYSTEMUTIL_XML_Node_getChildNodes((SYSTEMUTIL_XML_Node_t)prop_doc);

        if (nl == NULL)
        {
            UMS_LOG_INFO(("No child nodes in \"%s\"", xml));
        }
        else if (SYSTEMUTIL_XML_NodeList_length(nl) != 1u)
        {
            UMS_LOG_INFO(("Too many children in \"%s\"", xml));
            SYSTEMUTIL_XML_NodeList_free(nl);
        }
        else
        {
            SYSTEMUTIL_XML_Node_t node;
            const UMS_String node_name;
            uint32_t lprop;
            const UMS_String lprop_val;

            node = SYSTEMUTIL_XML_NodeList_item(nl, 0u);
            node_name = SYSTEMUTIL_XML_Node_getNodeName(node);

            lprop = UMS_SRSS_PROP_GetSrsProp(node_name);

            if (lprop != UMS_PROP_SRS_UNDEF)
            {
                tv->ums_srs_prop_id = lprop;
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

                lprop_val = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

                if (lprop_val != NULL)
                {
                    /* duplicate the string */
                    size_t str_size = ustrlen(lprop_val) + 1u;
                    tv->val = UMS_SV_alloc(str_size);

                    if (tv->val != NULL)
                    {
                        memcpy(tv->val, lprop_val, str_size);
                    }
                    else
                    {
                        UMS_LOG_ERROR(("Failed to alloc %u bytes.", str_size));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                }
                else
                {
                    tv->val = NULL;
                }
            }
            else
            {
                UMS_LOG_ERROR(("Property not recognised: \"%s\"", node_name));
            }

            SYSTEMUTIL_XML_NodeList_free(nl);
        }

        SYSTEMUTIL_XML_Document_free(prop_doc);
    }

    return upnp_err;
}

/** Parses a single Object Update from the original and new XML strings.
 *
 * @param[in] curr_xml - original value xml
 * @param[in] new_xml - new value xml
 * @param[out] update - parsed update
 * @return upnp error code
 */
static int32_t parseXMLUpdate(const UMS_String curr_xml,
                              const UMS_String new_xml,
                              struct UMS_CAT_Sch_Update *update)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    struct UMS_CAT_Obj_Tag_Value *pcurr = &(update->curr_tv);
    struct UMS_CAT_Obj_Tag_Value *pnew = &(update->new_tv);

    UMS_DECLARE_FN();

    pcurr->val = NULL;
    pcurr->ums_srs_prop_id = UMS_PROP_SRS_UNDEF;

    pnew->val = NULL;
    pnew->ums_srs_prop_id = UMS_PROP_SRS_UNDEF;

    if (curr_xml != NULL)
    {
        if (ustrlen(curr_xml) != 0u)
        {
            upnp_err = parseProperty(curr_xml, pcurr);
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (new_xml != NULL)
        {
            if (ustrlen(new_xml) != 0u)
            {
                upnp_err = parseProperty(new_xml, pnew);
            }
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if ((pnew->ums_srs_prop_id != UMS_PROP_SRS_UNDEF) &&
            (pcurr->ums_srs_prop_id != UMS_PROP_SRS_UNDEF) &&
            (pnew->ums_srs_prop_id != pcurr->ums_srs_prop_id))
        {
            upnp_err = SRS_E_INVALID_NEW_TAG;
            UMS_LOG_INFO(("Properties do not match: current %u, new %u",
                    pcurr->ums_srs_prop_id, pnew->ums_srs_prop_id));
        }
        else if ((pnew->ums_srs_prop_id == UMS_PROP_SRS_UNDEF) &&
                 (pcurr->ums_srs_prop_id == UMS_PROP_SRS_UNDEF))
        {
            upnp_err = SRS_E_BAD_METADATA;
            UMS_LOG_INFO(("Null properties for current and new."));
        }
        else
        {

        }
    }

    return upnp_err;
}

/** Locates the CurrentTagValue and NewTagValue parameters and then loops
 * through the CSV lists, generating UMS properties and current / new value
 * pairings.
 *
 * @param[in] action_request - action request ixml
 * @param[in] upd_list_size - array size of upd_list
 * @param[out] upd_list_len - number of entries used in upd_list
 * @param[out] upd_list - list of updated properties
 * @return
 */

static int32_t ParseUpdateScheduleReqParams(SYSTEMUTIL_XML_Node_t action_request,
                                            uint32_t upd_list_size,
                                            uint32_t *upd_list_len,
                                            struct UMS_CAT_Sch_Update update[])
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t i = 0u;
    const UMS_String curr_str;
    const UMS_String new_str;
    struct ums_csv_iterator *curr_it = NULL;
    struct ums_csv_iterator *new_it = NULL;
    const UMS_String empty_str = U("\0");

    UMS_DECLARE_FN();

    curr_str = UMS_IXML_NodeGetChildElementValue(action_request, U("CurrentTagValue"));
    new_str = UMS_IXML_NodeGetChildElementValue(action_request, U("NewTagValue"));

    UMS_LOG_DBG(("UpdateObject: CurrentTagValue = %s", curr_str));
    UMS_LOG_DBG(("UpdateObject: NewTagValue = %s", new_str));

    if (curr_str == NULL)
    {
        curr_str = empty_str;
    }

    if (new_str == NULL)
    {
        new_str = empty_str;
    }

    if (!SYSTEM_STATUS_IS_OK(UMS_CSVIteratorCreate(curr_str, &curr_it)))
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        UMS_LOG_WARN(("UMS_CSVIteratorCreate failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(UMS_CSVIteratorCreate(new_str, &new_it)))
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        UMS_LOG_WARN(("UMS_CSVIteratorCreate failed."));
    }
    else
    {
        UMS_String curr_el;
        UMS_String new_el;

        for (i = 0u;
             upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS;
             i++)
        {
            curr_el = NULL;
            new_el = NULL;

            (void)UMS_CSVIteratorNext(curr_it, &curr_el);
            (void)UMS_CSVIteratorNext(new_it, &new_el);

            if ((curr_el == NULL) &&
                (new_el == NULL))
            {
                /* We have reached the end of the input lists with identical
                 * numbers of parameters... break out of the loop.
                 */
                break;
            }
            else if (i == upd_list_size)
            {
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
                UMS_LOG_ERROR(("Tag lists too long (max %u).", upd_list_size));
            }
            else if ((curr_el == NULL) ||
                      (new_el == NULL))
            {
                /* differing numbers of parameters */
                upnp_err = SRS_E_PARAM_MISMATCH;
                UMS_LOG_ERROR(("Current and New tag lists of differing length."));
            }
            else
            {
                upnp_err = parseXMLUpdate(curr_el, new_el, &(update[i]));
            }
        }
    }

    /* cleanup */
    if (curr_it != NULL)
    {
        (void)UMS_CSVIteratorDestroy(curr_it);
    }

    if (new_it != NULL)
    {
        (void)UMS_CSVIteratorDestroy(new_it);
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        *upd_list_len = i;
    }
    else
    {
        freeUpdateListStrings(upd_list_size, update);
    }

    return upnp_err;
}

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_SRSS_Browse_Init(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEM_STATUS status = UMS_STATUS_OK;
    bool rt_prop_alloc = false;
    bool rs_prop_alloc = false;
    UMS_DECLARE_FN();

    if (f_srss_browse_init == true)
    {
        ret_status = UMS_STATUS_OK;
    }
    else
    {
        f_cds_item_buf = UMS_SV_alloc((size_t)UMS_PRJ_MAX_CDS_ITEM_MD_SIZE);

        if (f_cds_item_buf == NULL)
        {
            UMS_LOG_ERROR(("Failed to alloc CDS item buffer"));
            status = UMS_STATUS_FAILED;
        }

        if (status == UMS_STATUS_OK)
        {
            status = AllocateRTPropBitArrays();
            rt_prop_alloc = true;
        }

        if (status == UMS_STATUS_OK)
        {
            status = AllocateRSPropBitArrays();
            rs_prop_alloc = true;
        }

        if (status == UMS_STATUS_OK)
        {
            status = UMS_SRSS_Browse_UpdateProps();
        }

        if (status == UMS_STATUS_OK)
        {
            f_srss_browse_init = true;
            ret_status = UMS_STATUS_OK;
        }
    }

    if (ret_status != UMS_STATUS_OK)
    {
        if (rt_prop_alloc == true)
        {
            (void)FreeRTPropBitArrays();
        }

        if (rs_prop_alloc == true)
        {
            (void)FreeRSPropBitArrays();
        }

        if (f_cds_item_buf != NULL)
        {
            (void) UMS_SV_free(f_cds_item_buf);
            f_cds_item_buf = NULL;
        }
    }

    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_Browse_Term(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;

    if (f_srss_browse_init == true)
    {
        if (FreeRTPropBitArrays() != UMS_STATUS_OK)
        {
            ret_status = UMS_STATUS_FAILED;
        }

        if (FreeRSPropBitArrays() != UMS_STATUS_OK)
        {
            ret_status = UMS_STATUS_FAILED;
        }

        if (f_cds_item_buf != NULL)
        {
            if (!SYSTEM_STATUS_IS_OK(UMS_SV_free(f_cds_item_buf)))
            {
                ret_status = UMS_STATUS_FAILED;
            }
            f_cds_item_buf = NULL;
        }

        f_srss_browse_init = false;
    }
    else
    {
        ret_status = UMS_STATUS_FAILED;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_Browse_UpdateProps(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    UMS_String all_rt_props_str;
    UMS_DECLARE_FN();

    all_rt_props_str = UMS_SRSS_GetSupportedProperties(SRS_DT_REC_TASK);

    if (all_rt_props_str != NULL)
    {
        ret_status = ProcessSupportedProperties(all_rt_props_str,
                                                true,
                                                f_rt_ns_map,
                                                f_num_rt_ns);
        (void)UMS_SV_free(all_rt_props_str);
    }
    else
    {
        UMS_LOG_ERROR(("No recordTask properties"));
        ret_status = UMS_STATUS_FAILED;
    }

    if (ret_status == UMS_STATUS_OK)
    {
        UMS_String all_rs_props_str = UMS_SRSS_GetSupportedProperties(SRS_DT_REC_SCHED);

        if (all_rs_props_str != NULL)
        {
            ret_status = ProcessSupportedProperties(all_rs_props_str,
                                                    false,
                                                    f_rs_ns_map,
                                                    f_num_rs_ns);
            (void)UMS_SV_free(all_rs_props_str);
        }
        else
        {
            UMS_LOG_ERROR(("No recordSchedule properties"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    return ret_status;
}

void UMS_SRSS_Browse_SetLocatorType(const UMS_String d)
{
    f_loc_type = d;
}

void UMS_SRSS_Browse_SetProgCodeType(const UMS_String d)
{
    f_prog_code_type = d;
}

void UMS_SRSS_Browse_SetSeriesType(const UMS_String d)
{
    f_series_type = d;
}

void UMS_SRSS_Browse_SetPushType(const UMS_String d)
{
    f_push_type = d;
}

void UMS_SRSS_Browse_SetRecQualityType(const UMS_String d)
{
    f_quality_type = d;
}

SYSTEM_STATUS UMS_SRSS_GetRecSchedSrsDoc(const struct srs_rec_sched_params *params,
                                         SYSTEMUTIL_XML_Document_t *srs_doc)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    UMS_DECLARE_FN();

    if (UMS_SRSS_XML_Create(srs_doc) == UMS_STATUS_OK)
    {
        SYSTEMUTIL_XML_Element_t item = NULL;

        if (AddCommonRecSchProps(*srs_doc, params, &item)
            == UMS_STATUS_OK)
        {
            switch (params->class_name)
            {
                case UMS_CAT_SRS_CLASS_CDSEPG:
                {
                    ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                               UMS_PROP_SRS_DUR_LIMIT,
                                                               U("INFINITY"));

                    if (ret_status == UMS_STATUS_OK)
                    {
                        ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                                   UMS_PROP_SRS_DUR_LIMIT_EFFECT,
                                                                   U("FIRST"));
                    }

                    if (ret_status == UMS_STATUS_OK)
                    {
                        const UMS_String epg_prefix;
                        size_t prefix_len;

                        UMS_SRSS_GetEpgCDSPrefix(&epg_prefix, &prefix_len);

                        if (prefix_len == 0u)
                        {
                            UMS_LOG_ERROR(("EPG CDS prefix not configured"));
                            ret_status = UMS_STATUS_FAILED;
                        }
                        else
                        {
                            ret_status = AddSchedCDSProps(item,
                                                          params->params.event,
                                                          epg_prefix);
                        }
                    }
                    break;
                }

                case UMS_CAT_SRS_CLASS_CDSNONEPG:
                {
                    const UMS_String cds_obj_id_prefix;
                    size_t prefix_len;
                    SYSTEMLOCATOR_Handle locator;

                    /* Is this a review buffer booking ? */
                    if (params->params.cdsnonepg.is_manual_booking == false)
                    {
                        UMS_SRSS_GetReviewBuffCDSPrefix(&cds_obj_id_prefix, &prefix_len);
                        locator = params->params.cdsnonepg.review_buff_loc;
                    }
                    else
                    {
                        UMS_SRSS_GetServicesCDSPrefix(&cds_obj_id_prefix, &prefix_len);
                        locator = params->params.cdsnonepg.channel;
                    }

                    if (prefix_len == 0u)
                    {
                        UMS_LOG_WARN(("is_manual_booking = %d, CDS prefix not configured",
                                      params->params.cdsnonepg.is_manual_booking));
                    }
                    else
                    {
                        ret_status = AddSchedCDSProps(item,
                                                      locator,
                                                      cds_obj_id_prefix);
                    }

                    if (ret_status == UMS_STATUS_OK)
                    {
                        ret_status = UMS_SRSS_XML_AddMdateProp(item,
                                                UMS_PROP_SRS_START_TIME,
                                                params->params.cdsnonepg.start_time);
                    }

                    if (ret_status == UMS_STATUS_OK)
                    {
                        ret_status = UMS_SRSS_XML_AddUintProp(item,
                                                UMS_PROP_SRS_DURATION,
                                                params->params.cdsnonepg.duration);
                    }

                    if ((params->params.cdsnonepg.is_manual_booking == true) &&
                        (params->params.cdsnonepg.recurring == true))
                    {
                        if (ret_status == UMS_STATUS_OK)
                        {
                            ret_status = UMS_SRSS_XML_AddUintProp(item,
                                                    UMS_PROP_SRS_MAX_REC_TASKS,
                                                    params->params.cdsnonepg.rec_limits.max_num_recordings);
                        }

                        if (ret_status == UMS_STATUS_OK)
                        {
                            const UMS_String active_period_str;

                            active_period_str = GetActivePeriodStr(&params->params.cdsnonepg.rec_limits);

                            if (active_period_str != NULL)
                            {
                                ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                                           UMS_PROP_SRS_ACTIVE_PERIOD,
                                                                           active_period_str);
                            }
                            else
                            {
                                ret_status = UMS_STATUS_FAILED;
                            }
                        }
                    }
                    break;
                }

                case UMS_CAT_SRS_CLASS_CONTENTID:
                {
                    uint8_t matching_id[STR_FORMATTED_UINT_STORAGE];
                    UMS_FormatUint32(params->params.series.series_id, matching_id);

                    ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                               UMS_PROP_SRS_MATCHING_ID,
                                                               matching_id);

                    if (ret_status == UMS_STATUS_OK)
                    {
                        /* We only support series id via CreateRecordSchedule
                         * hence the series type. */
                        ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                                   UMS_PROP_SRS_MATCHING_ID_TYPE,
                                                                   f_series_type);
                    }

                    if (ret_status == UMS_STATUS_OK)
                    {
                        ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                                   UMS_PROP_SRS_DUR_LIMIT,
                                                                   U("INFINITY"));
                    }

                    if (ret_status == UMS_STATUS_OK)
                    {
                        ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                                   UMS_PROP_SRS_DUR_LIMIT_EFFECT,
                                                                   U("FIRST"));
                    }

                    if (ret_status == UMS_STATUS_OK)
                    {
                        ret_status = UMS_SRSS_XML_AddUintProp(item,
                                                UMS_PROP_SRS_MAX_REC_TASKS,
                                                params->params.series.rec_limits.max_num_recordings);
                    }

                    if (ret_status == UMS_STATUS_OK)
                    {
                        const UMS_String active_period_str;

                        active_period_str = GetActivePeriodStr(&params->params.series.rec_limits);

                        if (active_period_str != NULL)
                        {
                            ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                                       UMS_PROP_SRS_ACTIVE_PERIOD,
                                                                       active_period_str);
                        }
                        else
                        {
                            ret_status = UMS_STATUS_FAILED;
                        }
                    }
                    break;
                }

                case UMS_CAT_SRS_CLASS_PROGRAMCODE:

                    ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                               UMS_PROP_SRS_PROG_CODE,
                                                               params->params.program_code.prog_code);

                    if (ret_status == UMS_STATUS_OK && (NULL != params->params.program_code.offer_id))
                    {
                        ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                                   UMS_PROP_SRS_OFFER_ID,
                                                                   params->params.program_code.offer_id);
                    }

                    if (ret_status == UMS_STATUS_OK)
                    {
                        ret_status = UMS_SRSS_XML_AddUMSStringProp(item,
                                                                   UMS_PROP_SRS_PROG_CODE_TYPE,
                                                                   f_prog_code_type);
                    }
                    break;

                default:
                    UMS_LOG_ERROR(("Unknown class %u", params->class_name));
                    break;
            }
        }
    }

    if (ret_status != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to generate RecordSchedule SRS doc"));
        SYSTEMUTIL_XML_Document_free(*srs_doc);
    }

    return ret_status;
}

void UMS_SRSS_GetTask(struct ums_srsssm_action *handle,
                      SYSTEMUTIL_XML_Node_t request,
                      SYSTEMUTIL_XML_Node_t response)
{
    const char action[] = "GetRecordTask";
    const UMS_String ns;
    int32_t upnp_error_code;
    uint32_t version;

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);
    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const UMS_String rt_id;

        rt_id = UMS_IXML_NodeGetChildElementValue(request, U("RecordTaskID"));

        if (rt_id != NULL)
        {
            upnp_error_code
                = PrepareGetResponse(rt_id, ns, true, request, response);
        }
        else
        {
            UMS_LOG_ERROR(("Failed to get RecordTaskID"));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }
    else
    {
        UMS_LOG_ERROR(("Failed to validate request"));
    }

    if (UMS_SRSS_SSM_SendResponse(handle,
                                  response,
                                  upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }
}

void UMS_SRSS_GetSchedule(struct ums_srsssm_action *handle,
                          SYSTEMUTIL_XML_Node_t request,
                          SYSTEMUTIL_XML_Node_t response)
{
    const char action[] = "GetRecordSchedule";
    const UMS_String ns;
    int32_t upnp_error_code;
    uint32_t version;

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);
    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const UMS_String rs_id;

        rs_id = UMS_IXML_NodeGetChildElementValue(request,
                                                  U("RecordScheduleID"));

        if (rs_id != NULL)
        {
            upnp_error_code
                = PrepareGetResponse(rs_id, ns, false, request, response);
        }
        else
        {
            UMS_LOG_ERROR(("Failed to get RecordScheduleID"));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }
    else
    {
        UMS_LOG_ERROR(("Failed to validate request"));
    }

    if (UMS_SRSS_SSM_SendResponse(handle,
                                  response,
                                  upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }
}

void UMS_SRSS_BrowseTasks(struct ums_srsssm_action *handle,
                          SYSTEMUTIL_XML_Node_t request,
                          SYSTEMUTIL_XML_Node_t response)
{
    const char action[] = "BrowseRecordTasks";
    const UMS_String ns;
    int32_t upnp_error_code;
    uint32_t version;

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);
    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        SYSTEMUTIL_XML_Node_t node;

        node = UMS_IXML_NodeGetChildNode(request, U("RecordScheduleID"));

        if (node != NULL)
        {
            const UMS_String rs_id = UMS_IXML_GetChildTextNodeValue(
                                            (SYSTEMUTIL_XML_Element_t)node);

            upnp_error_code
                = PrepareBrowseResponse(rs_id, ns, true, request, response);
        }
        else
        {
            UMS_LOG_ERROR(("<RecordScheduleID> param not found"));

            upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }
    else
    {
        UMS_LOG_ERROR(("Failed to validate request"));
    }

    if (UMS_SRSS_SSM_SendResponse(handle,
                                  response,
                                  upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }
}

void UMS_SRSS_BrowseSchedules(struct ums_srsssm_action *handle,
                              SYSTEMUTIL_XML_Node_t request,
                              SYSTEMUTIL_XML_Node_t response)
{
    const char action[] = "BrowseRecordSchedules";
    const UMS_String ns;
    int32_t upnp_error_code;
    uint32_t version;

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code
            = PrepareBrowseResponse(NULL, ns, false, request, response);
    }
    else
    {
        UMS_LOG_ERROR(("Failed to validate request"));
    }

    if (UMS_SRSS_SSM_SendResponse(handle,
                                  response,
                                  upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }
}

void UMS_SRSS_XNDSGetUpdatableProps(struct ums_srsssm_action *handle,
                                    SYSTEMUTIL_XML_Node_t request,
                                    SYSTEMUTIL_XML_Node_t response)
{
    const char action[] = "X_NDS_GetUpdatablePropertyList";
    const UMS_String ns;
    int32_t upnp_error_code;
    uint32_t version;

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = PrepareUpdatablePropsResponse(response, ns);
    }
    else
    {
        UMS_LOG_ERROR(("Failed to validate request"));
    }

    if (UMS_SRSS_SSM_SendResponse(handle,
                                  response,
                                  upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }
}


void UMS_SRSS_XNDSUpdateSchedule(struct ums_srsssm_action *handle,
                                 SYSTEMUTIL_XML_Node_t request,
                                 SYSTEMUTIL_XML_Node_t response)
{
    const char action[] = "X_NDS_UpdateSchedule";
    const UMS_String ns = NULL;
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    uint32_t version = 0u;
    struct UMS_CAT_Sch_Update *upd_list = NULL;
    uint32_t upd_list_size = 0u;
    uint32_t upd_list_len = 0u;
    SYSTEM_STATUS status;
    struct rec_sch_id rec_sc_id = { 0 };
    struct ums_srs_status_response *ssm_reply = NULL;
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = UMS_SRSS_GetRecordScheduleId(request, &rec_sc_id);

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            enum ums_srs_property *properties_array = NULL;
            uint32_t num_of_properties = 0u;

            if ((NULL != cat_cbs->get_updatable_props_cb) &&
                (NULL != cat_cbs->update_schedule_cb))
            {
                status = cat_cbs->get_updatable_props_cb(
                                        &properties_array, &num_of_properties);

                if (SYSTEM_STATUS_IS_OK(status) && (num_of_properties > 0u))
                {
                    upd_list_size = num_of_properties;
                    upd_list = UMS_SV_calloc((size_t)upd_list_size, sizeof(*upd_list));

                    if (NULL != upd_list)
                    {
                        upnp_error_code = ParseUpdateScheduleReqParams(request,
                                                                       upd_list_size,
                                                                       &upd_list_len,
                                                                       upd_list);

                        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                        {
                            if (SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(response,
                                                            U("u:X_NDS_UpdateScheduleResponse"),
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
                                    ssm_reply->handle = handle;
                                    ssm_reply->response = response;

                                    struct UMS_CAT_RecSchID sch_id;
                                    sch_id.sch_id = rec_sc_id.id;
                                    sch_id.is_signup = rec_sc_id.signup;

                                    status = cat_cbs->update_schedule_cb(&sch_id,
                                                                         upd_list,
                                                                         upd_list_len,
                                                                         ssm_reply);
                                    if (status != UMS_CAT_STATUS_OK)
                                    {
                                        UMS_LOG_ERROR(("Update schedule failed "));
                                        upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                                        (void)UMS_SV_free(ssm_reply);
                                    }
                                }
                            }
                        }

                        /* free allocated property strings */
                        freeUpdateListStrings(upd_list_size, upd_list);

                        (void)UMS_SV_free(upd_list);
                    }
                    else
                    {
                        UMS_LOG_ERROR(("Failed to allocate memory"));

                        upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
                    }

                    if (NULL != cat_cbs->free_updatable_props_cb)
                    {
                        cat_cbs->free_updatable_props_cb(properties_array);
                    }
                }
                else
                {
                    if (SYSTEM_STATUS_IS_OK(status) && (num_of_properties == 0u))
                    {
                        UMS_LOG_ERROR(("Update schedule suppports 0 properties !"));
                        upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
                    }
                }
            }
            else
            {
                upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ACTION;
            }
        }
    }
    else
    {
        UMS_LOG_ERROR(("Failed to validate request"));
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

    return;
}

void UMS_SRSS_UpdateScheduleResp(uint32_t upnp_error_code,
                                 void *ums_priv)
{
    struct ums_srs_status_response *ssm_response = ums_priv;
    UMS_DECLARE_FN();

    if (ssm_response != NULL)
    {
        if ((int32_t)upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Update Schedule failed with upnp error %u", upnp_error_code));
        }

        if (UMS_SRSS_SSM_SendResponse(ssm_response->handle,
                                      ssm_response->response,
                                      (int32_t)upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }
        (void)UMS_SV_free(ssm_response);
    }
    else
    {
        UMS_LOG_ERROR(("Null priv passed"));

    }
    return;
}

