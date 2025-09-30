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
 *
 * File :        ums_srs_props.c
 * Description : This file handles the registering of the SRS properties with
 *               the SRS property group.
 *
 */

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "system_common.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_diag.h"
#include "ustring.h"
#include "ums_prop_conv.h"
#include "ums_srs_props.h"

/***************/
/* Local types */
/***************/

/** Stores static information about a SRS property */
struct prop_info
{
    enum ums_srs_property srs_prop; /**< SRS property */
    const UMS_String qname; /**< Qualified element name */
    const UMS_String qattr; /**< Qualified attribute name */
    enum ums_srs_prop_type prop_type; /**< Type of the property */
};

/*******************/
/* Local variables */
/*******************/

/** SRS property group id */
static uint32_t f_srs_pg_id;

/** SRS property table */
static const struct prop_info f_srs_props[] =
{
    { UMS_PROP_SRS_UNDEF, NULL, NULL, PROP_NO_TYPE},

    /* SRS Base properties */
    { UMS_PROP_SRS_TITLE, U("srs:title"), NULL, PROP_STRING },
    { UMS_PROP_SRS_CLASS, U("srs:class"), NULL, PROP_STRING },

    /* SRS Priority properties */
    { UMS_PROP_SRS_PRIORITY, U("srs:priority"), NULL, PROP_STRING },
    { UMS_PROP_SRS_DES_PRIORITY, U("srs:desiredPriority"), NULL, PROP_STRING },
    { UMS_PROP_SRS_DES_PRIORITY_TYPE, U("srs:desiredPriority"), U("type"), PROP_STRING },

    /* SRS Output control properties */
    { UMS_PROP_SRS_REC_DST, U("srs:recordDestination"), NULL, PROP_STRING },
    { UMS_PROP_SRS_REC_DST_MEDIA, U("srs:recordDestination"), U("mediaType"), PROP_STRING },
    { UMS_PROP_SRS_REC_DST_PREF, U("srs:recordDestination"), U("preference"), PROP_STRING },
    { UMS_PROP_SRS_DES_QUALITY, U("srs:desiredRecordQuality"), NULL, PROP_STRING },
    { UMS_PROP_SRS_DES_QUALITY_TYPE, U("srs:desiredRecordQuality"), U("type"), PROP_STRING },

    /* SRS Content Identification Related Properties */
    { UMS_PROP_SRS_CDS_ID, U("srs:scheduledCDSObjectID"), NULL, PROP_STRING },
    { UMS_PROP_SRS_START_TIME, U("srs:scheduledStartDateTime"), NULL, PROP_TIME },
    { UMS_PROP_SRS_DURATION, U("srs:scheduledDuration"), NULL, PROP_DDUR_S },
    { UMS_PROP_SRS_PROG_CODE, U("srs:scheduledProgramCode"), NULL, PROP_STRING },
    { UMS_PROP_SRS_PROG_CODE_TYPE, U("srs:scheduledProgramCode"), U("type"), PROP_STRING },
    { UMS_PROP_SRS_OFFER_ID, U("srs:X_offerId"), NULL, PROP_STRING },

    /* SRS Matching Content Criteria Properties */
    { UMS_PROP_SRS_MATCHING_ID, U("srs:matchingID"), NULL, PROP_STRING },
    { UMS_PROP_SRS_MATCHING_ID_TYPE, U("srs:matchingID"), U("type"), PROP_STRING },

    /* SRS Content Control Properties */
    { UMS_PROP_SRS_MAX_REC_TASKS, U("srs:totalDesiredRecordTasks"), NULL, PROP_UINT },
    { UMS_PROP_SRS_ACTIVE_PERIOD, U("srs:activePeriod"), NULL, PROP_STRING },
    { UMS_PROP_SRS_DUR_LIMIT, U("srs:durationLimit"), NULL, PROP_DDUR_S },
    { UMS_PROP_SRS_DUR_LIMIT_EFFECT, U("srs:durationLimit"), U("effect"), PROP_STRING },

    /* SRS Schedule State Properties */
    { UMS_PROP_SRS_SCH_STATE, U("srs:scheduleState"), NULL, PROP_STRING },
    { UMS_PROP_SRS_CURR_ERRORS, U("srs:scheduleState"), U("currentErrors"), PROP_STR_LIST },
    /* 160 */
    { UMS_PROP_SRS_ABNORMAL_TASKS, U("srs:abnormalTasksExist"), NULL, PROP_UINT },

    /* SRS Statistics Properties */
    { UMS_PROP_SRS_RS_TASK_COUNT, U("srs:currentRecordTaskCount"), NULL, PROP_UINT },

    /* SRS Task General Properties */
    { UMS_PROP_SRS_RT_SCH_ID, U("srs:recordScheduleID"), NULL, PROP_STRING },
    { UMS_PROP_SRS_RT_REC_CDS_ID, U("srs:recordedCDSObjectID"), NULL, PROP_STRING },

    /* SRS Task Content Identification Properties */
    { UMS_PROP_SRS_RT_CHAN_ID, U("srs:taskChannelID"), NULL, PROP_LOCATOR },
    { UMS_PROP_SRS_RT_CHAN_ID_TYPE, U("srs:taskChannelID"), U("type"), PROP_STRING},
    { UMS_PROP_SRS_RT_START_TIME, U("srs:taskStartDateTime"), NULL, PROP_TIME },
    { UMS_PROP_SRS_RT_DURATION, U("srs:taskDuration"), NULL, PROP_DDUR_S },

    { UMS_PROP_SRS_RT_PROG_CODE, U("srs:taskProgramCode"), NULL, PROP_STRING},
    { UMS_PROP_SRS_RT_PROG_CODE_TYPE, U("srs:taskProgramCode"), U("type"), PROP_STRING},
    { UMS_PROP_SRS_RT_REC_QUALITY, U("srs:recordQuality"), NULL, PROP_STRING },
    { UMS_PROP_SRS_RT_REC_QUALITY_TYPE, U("srs:recordQuality"), U("type"), PROP_STRING },

    /* SRS Task Matched Content Criteria Properties */
    { UMS_PROP_SRS_RT_MATCHED_ID, U("srs:matchedID"), NULL, PROP_STRING },
    { UMS_PROP_SRS_RT_MATCHED_ID_TYPE, U("srs:matchedID"), U("type"), PROP_STRING },

    /* SRS Task Matched Content Control Properties */
    { UMS_PROP_SRS_RT_DUR_LIMIT, U("srs:taskDurationLimit"), NULL, PROP_DDUR_S },
    { UMS_PROP_SRS_RT_DUR_LIMIT_EFFECT, U("srs:taskDurationLimit"), U("effect"), PROP_STRING },

    /* SRS Task State Properties */
    { UMS_PROP_SRS_RT_STATE, U("srs:taskState"), NULL, PROP_STRING },
    { UMS_PROP_SRS_RT_PHASE, U("srs:taskState"), U("phase"), PROP_STRING },
    { UMS_PROP_SRS_RT_SDT_MET, U("srs:taskState"), U("startDateTimeMet"), PROP_UINT },
    { UMS_PROP_SRS_RT_EDT_MET, U("srs:taskState"), U("endDateTimeMet"), PROP_UINT },
    { UMS_PROP_SRS_RT_RECORDING, U("srs:taskState"), U("recording"), PROP_UINT },
    { UMS_PROP_SRS_RT_BITS_RECD, U("srs:taskState"), U("someBitsRecorded"), PROP_UINT },
    { UMS_PROP_SRS_RT_BITS_MISS, U("srs:taskState"), U("someBitsMissing"), PROP_UINT },
    { UMS_PROP_SRS_RT_FB_RECD, U("srs:taskState"), U("firstBitsRecorded"), PROP_UINT },
    { UMS_PROP_SRS_RT_LB_RECD, U("srs:taskState"), U("lastBitsRecorded"), PROP_UINT },
    { UMS_PROP_SRS_RT_FTL_ERR, U("srs:taskState"), U("fatalError"), PROP_UINT },
    { UMS_PROP_SRS_RT_CURR_ERRORS, U("srs:taskState"), U("currentErrors"), PROP_STR_LIST },
    { UMS_PROP_SRS_RT_ERR_HIST, U("srs:taskState"), U("errorHistory"), PROP_STR_LIST },
    { UMS_PROP_SRS_RT_PENDING_ERR, U("srs:taskState"), U("pendingErrors"), PROP_STR_LIST },
    { UMS_PROP_SRS_RT_INFO_LIST, U("srs:taskState"), U("infoList"), PROP_STR_LIST },

    /* SRS NDS proprietary for RecordTaskID */
    { UMS_PROP_SRS_RT_ID, U("vx:X_NDSRecordTaskID"), NULL, PROP_STRING },
    { UMS_PROP_SRS_ADD_STATUS_INFO, U("srs:additionalStatusInfo"), NULL, PROP_STRING},

    { UMS_PROP_SRS_RECURRENCE, U("vx:X_recurrance"), NULL, PROP_STRING},
    { UMS_PROP_SRS_BOOKING_SAVE_OPTION, U("vx:X_bookingSaveOption"), NULL, PROP_STRING}
};

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_SRSS_PROP_Init(void)
{
    SYSTEM_STATUS ret_status;
    UMS_DECLARE_FN();

    /* Create property group for SRS */
    ret_status = UMS_PROP_CreatePG(NULL, NULL, NULL, &f_srs_pg_id);

    if (ret_status == UMS_STATUS_OK)
    {
        uint32_t idx;
        uint32_t ums_prop_id;

        /* Register all SRS properties - skipping first property, UMS_PROP_SRS_UNDEF */
        for (idx = 1u;
             ((idx < ARRAY_SIZE(f_srs_props)) && (ret_status == UMS_STATUS_OK));
             idx++)
        {
            /* We don't currently support sorting when browsing so set sortable to
             * false (along with searchable, since this is not supported by SRS).
             */
            ret_status = UMS_PROP_RegisterProp(f_srs_props[idx].qname,
                                               f_srs_props[idx].qattr,
                                               false,
                                               false,
                                               false,
                                               NULL,
                                               &ums_prop_id);

            if (ret_status == UMS_STATUS_OK)
            {
                /* Store table entry as the property's private data. This means
                 * that when we convert from UPnP property string to PG property
                 * we can then also easily get the corresponding SRS property
                 * value.
                 */
                ret_status = UMS_PROP_AddPropToPG(f_srs_pg_id,
                                                  ums_prop_id,
                                                  false,
                                                  (void *)&f_srs_props[idx]);
            }
        }
    }

    if (ret_status == UMS_STATUS_FAILED)
    {
        UMS_LOG_FATAL(("Failed to initialise SRS properties"));
    }

    return ret_status;
}

enum ums_srs_prop_type UMS_SRSS_PROP_GetType(enum ums_srs_property prop)
{
    enum ums_srs_prop_type prop_type = PROP_NO_TYPE;

    if ((prop > UMS_PROP_SRS_UNDEF) && (prop < UMS_PROP_SRS_LASTVALUE))
    {
        prop_type = f_srs_props[prop].prop_type;
    }

    return prop_type;
}

void UMS_SRSS_PROP_GetElAttr(enum ums_srs_property prop,
                             const UMS_String *upnp_ele,
                             const UMS_String *upnp_attr)
{
    if ((prop > UMS_PROP_SRS_UNDEF) && (prop < UMS_PROP_SRS_LASTVALUE))
    {
        *upnp_ele = f_srs_props[prop].qname;
        *upnp_attr = f_srs_props[prop].qattr;
    }
    else
    {
        *upnp_ele = NULL;
        *upnp_attr = NULL;
    }
}

enum ums_srs_property UMS_SRSS_PROP_GetSrsProp(const UMS_String prop_str)
{
    enum ums_srs_property srs_prop = UMS_PROP_SRS_UNDEF;
    uint32_t ums_prop_id;

    if (prop_str != NULL)
    {
        if (UMS_PROP_UpnpToUmsProp(prop_str, &ums_prop_id) == UMS_STATUS_OK)
        {
            struct prop_info *prop_info;

            if (UMS_PROP_PgGetPropPriv(f_srs_pg_id, ums_prop_id, (void **)&prop_info)
                    == UMS_STATUS_OK)
            {
                srs_prop = prop_info->srs_prop;
            }
        }
    }

    return srs_prop;
}
