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
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemutil_xml.h"

#include "ssm_upnp.h"

#include "ustring.h"
#include "ums_av.h"
#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_cfg.h"
#include "ums_ixml.h"
#include "ums_mem.h"
#include "ums_bit_array.h"
#include "ums_cds.h"
#include "ums_cds_srs.h"
#include "ums_srs_upnp_err.h"

#include "ums_srs.h"
#include "ums_srs_ssm.h"
#include "ums_srs_state.h"
#include "ums_srss.h"
#include "ums_srs_priv.h"
#include "ums_srs_browse.h"

#include "ums_srs_simple.h"

/* SRS action versions. These are the versions that have been
 * implemented. */
#define GET_SORT_CAP_VER 2u
#define GET_STATE_UID_VER 2u
#define GET_PROP_LIST_VER 2u

#define PS_REC_SCHED        0x01U
#define PS_REC_SCHED_PARTS  0x02U
#define PS_REC_TASK         0x04U
#define PS_CMN_TASK_SCHED   0x10U

/** Mask to pick up the data type */
#define DT_TYPE_MASK       0x0FU

struct prop_set_map
{
    const UMS_String data_type;
    uint8_t prop_set_flag;
};

/********************************************************************
 *
 * NOTE : if a property is added below and uses a new namespace then
 *        it must be added to f_supported_ns below.
 *
 ********************************************************************/

/* properties common to all data types */
#define CMN_PROP "srs:@id,srs:title,srs:class,"

/* properties common to RecordTask and RecordSchedule data types */
#define CMN_TASK_SCHED_PROP \
      "srs:priority,srs:desiredPriority,srs:desiredPriority@type,"\
      "srs:recordDestination,srs:recordDestination@mediaType,"\
      "srs:recordDestination@preference,srs:desiredRecordQuality,"\
      "srs:desiredRecordQuality@type,srs:cdsReference@link,"

/* RecordSchedule properties*/
#define SCHED_PROP \
      "srs:scheduledCDSObjectID,srs:scheduleState,"\
      "srs:scheduleState@currentErrors,srs:abnormalTasksExist,"\
      "srs:currentRecordTaskCount,srs:scheduledProgramCode,srs:scheduledProgramCode@type,"\
      "srs:matchingID,srs:matchingID@type,srs:durationLimit,srs:durationLimit@effect,"\
      "srs:scheduledStartDateTime,srs:scheduledDuration,srs:totalDesiredRecordTasks,"\
      "srs:activePeriod,srs:additionalStatusInfo"

/* RecordScheduleParts properties*/
#define SCHED_PARTS_PROP \
      "srs:scheduledCDSObjectID,srs:scheduledStartDateTime,"\
      "srs:scheduledDuration,srs:matchingID,srs:matchingID@type,"\
      "srs:scheduledProgramCode,srs:scheduledProgramCode@type,"\
      "vx:X_NDSRecordTaskID"

/* RecordTask properties*/
#define TASK_PROP \
      "srs:recordScheduleID,srs:taskChannelID,"\
      "srs:taskStartDateTime,srs:taskDuration,srs:taskProgramCode,srs:taskProgramCode@type,"\
      "srs:recordQuality,srs:recordQuality@type,srs:matchedID,"\
      "srs:matchedID@type,srs:recordedCDSObjectID,srs:recordedCDSObjectID@link,"\
      "srs:taskDurationLimit,srs:taskDurationLimit@effect,srs:taskState,"\
      "srs:taskState@phase,srs:taskState@startDateTimeMet,"\
      "srs:taskState@endDateTimeMet,srs:taskState@recording,"\
      "srs:taskState@someBitsRecorded,"\
      "srs:taskState@someBitsMissing,"\
      "srs:taskState@firstBitsRecorded,"\
      "srs:taskState@lastBitsRecorded,"\
      "srs:taskState@fatalError,srs:taskState@currentErrors,"\
      "srs:taskState@errorHistory,srs:taskState@pendingErrors,"\
      "srs:taskState@infoList"

static const UMS_String f_sort_caps_str = U("");

/* scheduledCDSObjectID can reference EPG or service container items and
 * recordedCDSObjectID references the booking container so we need three
 * sets of properties.
 */

/* CSV list of CDS properties associated with RecordSchedule */
static UMS_String f_rs_cds_props = NULL;

/* String length of CSV list of CDS properties associated with RecordSchedule */
static size_t f_rs_cds_props_len = 0u;

/* CSV list of CDS properties associated with RecordTask */
static UMS_String f_rt_cds_props = NULL;

/* String length of CSV list of CDS properties associated with RecordTask */
static size_t f_rt_cds_props_len = 0u;

/** Number of supported namespaces followed by list of namespaces */
static const UMS_String f_supported_ns[] = {U("srs"),
                                            U("upnp"),
                                            U("dc"),
                                            U("vx"),
                                            U("didl-lite")};

SYSTEM_STATUS UMS_SRSS_SetCDSProps(uint32_t epg_container_id,
                                   uint32_t services_container_id,
                                   uint32_t bookings_container_id,
                                   uint32_t review_buffer_container_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    struct bit_array *epg_props = NULL;
    struct bit_array *services_props = NULL;
    struct bit_array *bookings_props = NULL;
    struct bit_array *rbuff_props = NULL;
    UMS_DECLARE_FN();

    /* clear the current properties */
    if (f_rs_cds_props != NULL)
    {
        (void)UMS_SV_free(f_rs_cds_props);
        f_rs_cds_props = NULL;
        f_rs_cds_props_len = 0u;
    }

    if (f_rt_cds_props != NULL)
    {
        (void)UMS_SV_free(f_rt_cds_props);
        f_rt_cds_props = NULL;
        f_rt_cds_props_len = 0u;
    }

    if (epg_container_id != UMS_CDS_INVALID_CONTAINER_ID)
    {
        epg_props = UMS_CDSS_GetContProperties(epg_container_id);

        if (epg_props == NULL)
        {
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if ((ret_status == UMS_STATUS_OK) &&
        (services_container_id != UMS_CDS_INVALID_CONTAINER_ID))
    {
        services_props = UMS_CDSS_GetContProperties(services_container_id);

        if (services_props == NULL)
        {
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if ((ret_status == UMS_STATUS_OK) &&
        (bookings_container_id != UMS_CDS_INVALID_CONTAINER_ID))
    {
        bookings_props = UMS_CDSS_GetContProperties(bookings_container_id);

        if (bookings_props == NULL)
        {
            ret_status = UMS_STATUS_FAILED;
        }

    }

    if ((ret_status == UMS_STATUS_OK) &&
        (review_buffer_container_id != UMS_CDS_INVALID_CONTAINER_ID))
    {
        rbuff_props = UMS_CDSS_GetContProperties(review_buffer_container_id);

        if (rbuff_props == NULL)
        {
            ret_status = UMS_STATUS_FAILED;
        }

    }

    if (ret_status == UMS_STATUS_OK)
    {
        /* RecordSchedule scheduledCDSObjectID property includes CDS properties
         * from the EPG, services and review buffer containers. */
        if ((epg_props != NULL) || (services_props != NULL) || (rbuff_props != NULL))
        {
            struct bit_array *cds_props = NULL;

            /* Containers can have duplicate properties e.g. dc:title
             * so OR bit arrays together before converting to CSV property list. */
            if (epg_props != NULL)
            {
                cds_props = epg_props;
            }

            if (services_props != NULL)
            {
                if (cds_props == NULL)
                {
                    cds_props = services_props;
                }
                else
                {
                    UMS_BITARRAY_BitwiseOREquals(cds_props, services_props, cds_props);
                }
            }

            if (rbuff_props != NULL)
            {
                if (cds_props == NULL)
                {
                    cds_props = rbuff_props;
                }
                else
                {
                    UMS_BITARRAY_BitwiseOREquals(cds_props, rbuff_props, cds_props);
                }
            }

            f_rs_cds_props = UMS_CDSS_PropCSVFromBitArray(cds_props, false, true);

            if (f_rs_cds_props != NULL)
            {
                f_rs_cds_props_len = ustrlen(f_rs_cds_props);
            }
            else
            {
                ret_status = UMS_STATUS_FAILED;
            }
        }

        if (ret_status == UMS_STATUS_OK)
        {
            if (bookings_props != NULL)
            {
                /* RecordTask properties include CDS properties from the bookings container */
                f_rt_cds_props = UMS_CDSS_PropCSVFromBitArray(bookings_props, false, true);

                if (f_rt_cds_props != NULL)
                {
                    f_rt_cds_props_len = ustrlen(f_rt_cds_props);
                }
                else
                {
                    ret_status = UMS_STATUS_FAILED;
                    (void)UMS_SV_free(f_rs_cds_props);
                    f_rs_cds_props = NULL;
                    f_rs_cds_props_len = 0u;
                }
            }
        }
    }

    if (epg_props != NULL)
    {
        UMS_BITARRAY_Free(epg_props);
    }

    if (services_props != NULL)
    {
        UMS_BITARRAY_Free(services_props);
    }

    if (bookings_props != NULL)
    {
        UMS_BITARRAY_Free(bookings_props);
    }

    if (rbuff_props != NULL)
    {
        UMS_BITARRAY_Free(rbuff_props);
    }

    if (ret_status == UMS_STATUS_OK)
    {
        ret_status = UMS_SRSS_Browse_UpdateProps();
    }

    if (ret_status != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_SRSS_SetCDSProps failed"));
    }

    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_GetSupportedNamespaces(const UMS_String data_type,
                                              uint32_t *num_ns,
                                              const UMS_String *ns[])
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    /* currently all three data types have the same namespace */
    if ((num_ns != NULL) && (ns != NULL))
    {
        *num_ns = ARRAY_SIZE(f_supported_ns);
        *ns = f_supported_ns;
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}

UMS_String UMS_SRSS_GetSupportedProperties(const UMS_String data_type)
{
    static const struct prop_set_map prop_set_map_tbl[3] =
    {
        {SRS_DT_REC_SCHED, PS_REC_SCHED | PS_CMN_TASK_SCHED},
        {SRS_DT_REC_SCHED_PARTS, PS_REC_SCHED_PARTS},
        {SRS_DT_REC_TASK, PS_REC_TASK | PS_CMN_TASK_SCHED}
    };

    char *val = NULL;
    char *prop_str = NULL;
    size_t alloc_size;
    uint32_t i;
    bool cmn_ts_prop;

    for (i = 0u; i < ARRAY_SIZE(prop_set_map_tbl); i++)
    {
        if (ustrcmp(data_type, prop_set_map_tbl[i].data_type) == 0)
        {
            alloc_size = sizeof(CMN_PROP);

            cmn_ts_prop = ((prop_set_map_tbl[i].prop_set_flag & PS_CMN_TASK_SCHED)
                            == PS_CMN_TASK_SCHED);

            if (cmn_ts_prop)
            {
                alloc_size += sizeof(CMN_TASK_SCHED_PROP);

                if ((prop_set_map_tbl[i].prop_set_flag & PS_REC_SCHED) != 0U)
                {
                    alloc_size += sizeof(SCHED_PROP);
                    /* add one for ',' */
                    alloc_size += (f_rs_cds_props_len + 1u);
                    prop_str = SCHED_PROP;
                }
                else if ((prop_set_map_tbl[i].prop_set_flag & PS_REC_TASK) != 0U)
                {
                    alloc_size += sizeof(TASK_PROP);
                    /* add one for ',' */
                    alloc_size += (f_rt_cds_props_len + 1u);
                    prop_str = TASK_PROP;
                }
                else
                {
                    /* do nothing */
                }
            }
            else if ((prop_set_map_tbl[i].prop_set_flag & PS_REC_SCHED_PARTS) != 0U)
            {
                alloc_size += sizeof(SCHED_PARTS_PROP);
                prop_str = SCHED_PARTS_PROP;
            }
            else
            {
                /* do nothing */
            }

            val = UMS_SV_alloc(alloc_size);

            if ((val != NULL) && (prop_str != NULL))
            {
                if (cmn_ts_prop)
                {
                    (void)snprintf(val,
                                   alloc_size,
                                   "%s%s%s",
                                   CMN_PROP,
                                   CMN_TASK_SCHED_PROP,
                                   prop_str);

                    if ((prop_set_map_tbl[i].prop_set_flag & PS_REC_SCHED) != 0U)
                    {
                        /* scheduledCDSObjectID is supported for RS and can
                         * reference EPG and service objects. */
                        if (f_rs_cds_props != NULL)
                        {
                            (void)ustrcat(val, ",");
                            (void)ustrcat(val, f_rs_cds_props);

                        }
                    }
                    else
                    {
                        /* recordTask
                         *
                         * recordedCDSObjectID is supported for RT and can
                         * reference booking objects */
                        if (f_rt_cds_props != NULL)
                        {
                            (void)ustrcat(val, ",");
                            (void)ustrcat(val, f_rt_cds_props);

                        }

                    }
                }
                else
                {
                    (void)snprintf(val,
                                   alloc_size,
                                   "%s%s",
                                   CMN_PROP,
                                   prop_str);
                }
            }
            break;
        }
    }

    return (UMS_String)val;
}

/**********************/
/* Exported functions */
/**********************/

/* Exported by ums_srs_priv.h */
int32_t UMS_SRSS_ValidateActionNode(SYSTEMUTIL_XML_Node_t action_request,
                                    const char *action,
                                    size_t action_bufsize,
                                    const UMS_String *namespace,
                                    uint32_t *version)
{
    const UMS_String ns;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    const uint8_t *upnp_srs_uri_root = UMS_SRSS_GetSrsUriRoot();

    UMS_DECLARE_FN();

    ns = SYSTEMUTIL_XML_Node_getNamespaceURI(action_request);
    if (ns != NULL)
    {
        size_t len = ustrlen(upnp_srs_uri_root);

        if (ustrncmp(upnp_srs_uri_root, ns, len) == 0)
        {
            const UMS_String el_name;

            el_name = SYSTEMUTIL_XML_Node_getLocalName(action_request);
            if (el_name != NULL)
            {
                if (ustrncmp((const UMS_String) action, el_name,
                             action_bufsize) == 0)
                {
                    uint8_t ver;
                    /* Works for single digit versions */
                    ver = ns[len];
                    ver -= (uint8_t)'0';

                    if ((ver <= 0u) || (ver > SRS_IMPL_VER))
                    {
                        UMS_LOG_WARN(("%s:%u version not supported",
                                      action, ver));
                        upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
                    }
                    else
                    {
                        *version = ver;
                        *namespace = ns;

                        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                    }
                }
            }
        }
    }

    return upnp_err;
}

void UMS_SRSS_GetSortCapabilities(SYSTEMUTIL_XML_Node_t action_request,
                                  SYSTEMUTIL_XML_Node_t action_result,
                                  int32_t *error_code)
{
    SYSTEMUTIL_XML_Element_t response_node;

    UMS_DECLARE_FN();

    if ((action_request == NULL) || (action_result == NULL))
    {
        UMS_LOG_WARN(("action parameter is NULL!"));
        *error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        const char action[] = "GetSortCapabilities";
        const UMS_String ns;
        int32_t upnp_err;
        uint32_t version;

        upnp_err = UMS_SRSS_ValidateActionNode(action_request, action,
                                               sizeof(action),
                                               &ns, &version);

        if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_WARN(("%s namespace URI incorrect or unspecified",
                          action));
        }
        else if (version > GET_SORT_CAP_VER)
        {
            UMS_LOG_WARN(("%s:%u version not supported",
                          action, version));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
        }
        else if (!SYSTEM_STATUS_IS_OK(
                     UMS_IXML_AppendNewChildElementNS(action_result,
                                             U("u:GetSortCapabilitiesResponse"),
                                             U("xmlns:u"),
                                             ns,
                                             &response_node)))
        {
            UMS_LOG_ERROR(("appendNewChildElementNS failed!"));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else if (!SYSTEM_STATUS_IS_OK(
                     UMS_IXML_AppendChildElementAndTextNode(
                         (SYSTEMUTIL_XML_Node_t)response_node,
                         U("SortCaps"),
                         f_sort_caps_str,
                         NULL)))
        {
            UMS_LOG_ERROR(("appendChildElementAndTextNode failed!"));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else if (!SYSTEM_STATUS_IS_OK(
                     UMS_IXML_AppendChildElementAndTextNodeUInt(
                         (SYSTEMUTIL_XML_Node_t)response_node,
                         U("SortLevelCap"),
                         0u,
                         NULL)))
        {
            UMS_LOG_ERROR(("appendChildElementAndTextNodeUInt failed!"));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }

        *error_code = upnp_err;
    }
}

void UMS_SRSS_GetStateUpdateID(struct ums_srsssm_action *handle,
                               SYSTEMUTIL_XML_Node_t request,
                               SYSTEMUTIL_XML_Node_t response)
{
    SYSTEMUTIL_XML_Element_t response_node;
    int32_t upnp_err;
    const char action[] = "GetStateUpdateID";
    const UMS_String ns;
    uint32_t version;

    UMS_DECLARE_FN();

    upnp_err = UMS_SRSS_ValidateActionNode(request, action,
                                           sizeof(action),
                                           &ns, &version);

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_WARN(("%s namespace URI incorrect or unspecified",
                      action));
    }
    else if (version > GET_STATE_UID_VER)
    {
        UMS_LOG_WARN(("%s:%u version not supported",
                      action, version));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    }
    else if (!SYSTEM_STATUS_IS_OK(
                 UMS_IXML_AppendNewChildElementNS(response,
                                                  U("u:GetStateUpdateIDResponse"),
                                                  U("xmlns:u"),
                                                  ns,
                                                  &response_node)))
    {
        UMS_LOG_ERROR(("appendNewChildElementNS failed!"));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else if (!SYSTEM_STATUS_IS_OK(
                 UMS_IXML_AppendChildElementAndTextNodeUInt(
                     (SYSTEMUTIL_XML_Node_t)response_node,
                     U("Id"),
                     UMS_SRSS_ST_GetUpdateID(),
                     NULL)))
    {
        UMS_LOG_ERROR(("appendChildElementAndTextNodeUInt failed!"));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    if (UMS_SRSS_SSM_SendResponse(handle, response, upnp_err)
        != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }
}

void UMS_SRSS_GetPropertyList(SYSTEMUTIL_XML_Node_t action_request,
                              SYSTEMUTIL_XML_Node_t action_result,
                              int32_t *error_code)
{
    const UMS_String data_type;
    UMS_String prop_list;
    SYSTEMUTIL_XML_Element_t response_node;

    UMS_DECLARE_FN();

    if ((action_request == NULL) || (action_result == NULL))
    {
        UMS_LOG_WARN(("action parameter is NULL!"));
        *error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        const char action[] = "GetPropertyList";
        const UMS_String ns;
        int32_t upnp_err;
        uint32_t version;

        upnp_err = UMS_SRSS_ValidateActionNode(action_request, action,
                                               sizeof(action),
                                               &ns, &version);

        if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_WARN(("%s namespace URI incorrect or unspecified",
                          action));
        }
        else if (version > GET_PROP_LIST_VER)
        {
            UMS_LOG_WARN(("%s:%u version not supported",
                          action, version));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
        }
        else
        {
            data_type = UMS_IXML_NodeGetChildElementValue(action_request,
                                                          U("DataTypeID"));
            if (data_type != NULL)
            {
                prop_list = UMS_SRSS_GetSupportedProperties(data_type);
                if (prop_list != NULL)
                {
                    if (!SYSTEM_STATUS_IS_OK(
                        UMS_IXML_AppendNewChildElementNS(action_result,
                                                         U("u:GetPropertyListResponse"),
                                                         U("xmlns:u"),
                                                         ns,
                                                         &response_node)))
                    {
                        UMS_LOG_ERROR(("appendNewChildElementNS failed!"));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(
                            UMS_IXML_AppendChildElementAndTextNode(
                                          (SYSTEMUTIL_XML_Node_t)response_node,
                                          U("PropertyList"),
                                          prop_list,
                                          NULL)))
                    {
                        UMS_LOG_ERROR(("appendChildElementAndTextNode failed!"));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                    else
                    {
                        *error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                    }

                    (void)UMS_SV_free(prop_list);
                }
                else
                {
                    UMS_LOG_ERROR(("Invalid DataTypeID"));
                    upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
                }
            }
            else
            {
                UMS_LOG_ERROR(("Missing DataTypeID"));
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
            }
        }

        *error_code = upnp_err;
    }
}

/** Parses RecordScheduleID to get the booking id and type.
 *
 * @param[in] request - RecordSchedule request.
 *
 * @param[out] sch_id - booking id and type.
 *
 * @return SSM UPNP error code
 */
int32_t UMS_SRSS_GetRecordScheduleId(SYSTEMUTIL_XML_Node_t request,
                                     struct rec_sch_id *sch_id)
{
    int32_t upnp_error_code = SRS_E_INVALID_RS;
    const UMS_String srs_obj_id;

    srs_obj_id = UMS_IXML_NodeGetChildElementValue(request, U("RecordScheduleID"));

    if (srs_obj_id != NULL)
    {
        if (UMS_SRSS_ParseRecordScheduleID(srs_obj_id, sch_id) == UMS_SRS_STATUS_OK)
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    return upnp_error_code;
}


/** Parses UMS_SRSS_XNDSGetRecordTaskIDs to get the list of booking ids.
 *
 * @param[in] request - RecordSchedule request.
 *
 * @param[out] UMS_BM_RemoveSchedParams - num of bookings, list of booking ids(bookings_list).
 *
 * @return SSM UPNP error code
 */
int32_t UMS_SRSS_XNDSGetRecordTaskIds(SYSTEMUTIL_XML_Node_t request,
                                      struct UMS_BM_RemoveSchedParams *remove_params)
{
    int32_t upnp_error_code = SRS_E_INVALID_RS;
    const UMS_String srs_obj_id;

    srs_obj_id = UMS_IXML_NodeGetChildElementValue(request, U("vx:RecordTaskIds"));

    if (srs_obj_id != NULL)
    {
        if (UMS_SRSS_XNDSParseRecordTaskIDs(srs_obj_id, remove_params) == UMS_SRS_STATUS_OK)
        {
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    return upnp_error_code;
}

