/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_dp.c
 *       Author       : Chinnu R,
 *       Created      : 10/14/2014 02:50:07 PM
 *       Originated   :
 *       Description  : Query module for Evo DB Planner
 *
 **************************************************************************************/

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* cmcf includes */
#include "diag_log.h"

/* API includes */
#include "apitype.h"
#include "locator.h"
#include "content_util.h"
#include "system_common.h"
#include "apisienq.h"
#include "apirtc.h"

#include "memcfg.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "cdvr_notification_hdl_tb.h"
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

/* Internal Includes */
#include "apippm.h"

#include "ppm_internal.h"
#include "ppm_dp.h"
#include "pvr_internal.h"

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/

static PPM_INT_STATUS PPM_DP_GetProgIDFromContentIdentifier(
                                            _in_ uint8_t *content_id,
                                            _out_ uint32_t *prog_id);

/* Function Definitions */
/* \brief Rerieves PPM booking type for given program id */
PPM_INT_STATUS PPM_DP_GetBookingTypeByProgID(ULONG prog_id, PPM_API_BOOKING_TYPE *booking_type,
    PPM_API_BOOKING_STRATEGY *booking_strategy, PPM_API_BOOKING_RECURRENCE *recurrence)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT result = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY ppvr_res_content[] = {
                                                {EMD_PLANNER_PROP_STRATEGY_RECORD},
                                                {EMD_PLANNER_PROP_BOOKING_TYPE},
                                                {EMD_PLANNER_PROP_STRATEGY_REMIND},
                                                {EMD_PLANNER_PROP_IS_MANUAL_RECORD},
                                                {EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT},
                                                {EMD_PLANNER_PROP_IS_AUTO_TUNE}
                                              };
    BOOLEAN is_remind = FALSE;
    BOOLEAN is_record = FALSE;
    BOOLEAN is_manual = FALSE;
    ULONG xbooking_type = DBP_BOOKING_TYPE_UNDEF;
    BOOLEAN is_download = FALSE;
    BOOLEAN is_auto_tune = FALSE;

    result.num_of_properties = sizeof(ppvr_res_content)/sizeof(DBP_CONTENT_PROPERTY);
    result.content_property =  &ppvr_res_content[0];
    sys_status = DBP_GetContentProperties(prog_id, &result);

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        is_record = (BOOLEAN) ppvr_res_content[0].property_value.integer_value;
        xbooking_type = ppvr_res_content[1].property_value.integer_value;
        is_remind = (BOOLEAN) ppvr_res_content[2].property_value.integer_value;
        is_manual = (BOOLEAN) ppvr_res_content[3].property_value.integer_value;
        is_download = (BOOLEAN) ppvr_res_content[4].property_value.integer_value;
        is_auto_tune = (BOOLEAN) ppvr_res_content[5].property_value.integer_value;

        /* Record Booking */
        if( is_record == TRUE)
        {
            /* DBP_BOOKING_TYPE_REMBOOK is supported on XTV 1.4.9.5 stream onwards. */
            if((xbooking_type & DBP_BOOKING_TYPE_REMBOOK) == DBP_BOOKING_TYPE_REMBOOK)
            {
                *booking_type = PPM_API_BOOKING_TYPE_REMOTE_RECORD;
            }
            else if((xbooking_type & DBP_BOOKING_TYPE_PUSH) == DBP_BOOKING_TYPE_PUSH)
            {
                *booking_type = PPM_API_BOOKING_TYPE_XPUSH;
            }
            else
            {
                *booking_type = PPM_API_BOOKING_TYPE_RECORD;
            }

            if(is_manual == TRUE)
            {
                *booking_strategy = PPM_API_BOOKING_STRATEGY_TIMEBASE;
                //TODO:: recurrence could be multiple also needs to revisit
            }
            else
            {
                *booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            }
        }

        /* Remind Booking */
        if(is_remind == TRUE)
        {
            *booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

            if((xbooking_type & DBP_BOOKING_TYPE_REMBOOK) == DBP_BOOKING_TYPE_REMBOOK)
            {
                *booking_type = PPM_API_BOOKING_TYPE_REMOTE_REMIND;
            }
            else
            {
                *booking_type = PPM_API_BOOKING_TYPE_REMIND;
            }
        }

        if(is_download == TRUE)
        {
            *booking_strategy = PPM_API_BOOKING_STRATEGY_ON_DEMAND;
            if ((xbooking_type & DBP_BOOKING_TYPE_REMBOOK) == DBP_BOOKING_TYPE_REMBOOK)
            {
                *booking_type = PPM_API_BOOKING_TYPE_REMOTE_DOWNLOAD;
            }
            else
            {
                *booking_type = PPM_API_BOOKING_TYPE_DOWNLOAD;
            }
        }

        if((xbooking_type & DBP_BOOKING_TYPE_SERIES) == DBP_BOOKING_TYPE_SERIES &&
            (xbooking_type & DBP_BOOKING_TYPE_RECURRING) == DBP_BOOKING_TYPE_RECURRING)
        {
            *recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
        }
        else
        {
            *recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
        }
    }

    return SYSTEM_STATUS_TO_PPM_INT_STATUS(sys_status);
}

/* \brief Updates content properties in EvoDB and in local target if requires */
PPM_INT_STATUS PPM_DP_UpdateContentProperties(ULONG program_id, DBP_CONTENT_PROPERTY *update_prop,
    ULONG num_of_properties, PPM_API_TARGET_TYPE ppm_target_type)
{
#define NUM_OF_UPDATE_PROGRAMS (1)

    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT filter_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT update_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY filter_prop[NUM_OF_UPDATE_PROGRAMS] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    /* To update in PPVR - start */

    PPM_DECLARE_FUNCTION(("PPM_DP_UpdateContentProperties"));
    PPM_LOG_FN_ENTRY();

    /* Fill Filter properties */
    filter_prop[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_prop[0].property_value.integer_value = program_id;

    filter_content_element.num_of_properties = NUM_OF_UPDATE_PROGRAMS;
    filter_content_element.content_property = &filter_prop[0];

    /* Link the properties */
    update_content_element.content_property = update_prop;
    update_content_element.num_of_properties = num_of_properties;

    /* Update the content with the list of properties */
    status = DBP_UpdateDVRContent(&filter_content_element, &update_content_element, NUM_OF_UPDATE_PROGRAMS);
    if ((PPM_API_TARGET_TYPE_LOCAL_PVR == ppm_target_type) && (SYSTEM_STATUS_IS_OK(status)))
    {
        status |= DBP_UpdateContentToLocalCatalog(&filter_content_element, &update_content_element);
    }
    else
    {
        PPM_LOG_ERROR(("PPM_DP_UpdateContentProperties: "
            "Unhandled target type"));
    }

    /* To update in PPVR - end */
    return SYSTEM_STATUS_TO_PPM_INT_STATUS(status);
}

/* \brief Gives reminder content basic properties from EvoDB */
PPM_INT_STATUS PPM_DP_GetReminderContentBasicProps(ULONG prog_id,
    PPM_REMINDER_CONTENT_BASIC_PROPS *rem_basic_props)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT result = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY ppvr_res_content[] =   {
                                                    {EMD_PLANNER_PROP_XTV_EVENT_STATUS},
                                                    {EMD_PLANNER_PROP_BOOKING_TYPE},
                                                    {EMD_PLANNER_PROP_EVENT_START_TIME},
                                                    {EMD_PLANNER_PROP_DURATION},
                                                    {EMD_PLANNER_PROP_IS_REMINDER_SHOWN},
                                                    {EMD_PLANNER_PROP_STRATEGY_REMIND},
                                                    {EMD_PLANNER_PROP_IS_AUTO_TUNE}
                                                };

    PPM_DECLARE_FUNCTION(("PPM_DP_GetReminderContentBasicProps"));
    PPM_LOG_FN_ENTRY();

    if (NULL != rem_basic_props)
    {
        result.num_of_properties = sizeof(ppvr_res_content)/sizeof(DBP_CONTENT_PROPERTY);
        result.content_property =  &ppvr_res_content[0];
        status = DBP_GetContentProperties(prog_id, &result);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            rem_basic_props->reminde_status = ppvr_res_content[0].property_value.integer_value;
            rem_basic_props->booking_type = ppvr_res_content[1].property_value.integer_value;
            rem_basic_props->start_time = ppvr_res_content[2].property_value.integer_value;
            rem_basic_props->duration = ppvr_res_content[3].property_value.integer_value;
            rem_basic_props->is_reminder_shown = (BOOLEAN)ppvr_res_content[4].property_value.integer_value;
            rem_basic_props->reminder_strategy = (BOOLEAN)ppvr_res_content[5].property_value.integer_value;
            rem_basic_props->is_auto_tune = (BOOLEAN)ppvr_res_content[6].property_value.integer_value;;

            PPM_LOG_INFO(("PPM_DP_GetReminderContentBasicProps: "
                "Done reminde_status[%lu] booking_type[%lu] start_time[%lu] duration[%lu] is_rem_shown[%u] remainder_stratergy[%u] is_auto_tune[%u]",
            rem_basic_props->reminde_status, rem_basic_props->booking_type, rem_basic_props->start_time,
            rem_basic_props->duration, rem_basic_props->is_reminder_shown, rem_basic_props->reminder_strategy,
            rem_basic_props->is_auto_tune));
        }
    }

    return SYSTEM_STATUS_TO_PPM_INT_STATUS(status);
}

/* \brief Gives ScheduleInstanceId of the content from EvoDB */
PPM_INT_STATUS PPM_DP_GetScheduleInstanceIdByProgID(ULONG prog_id, uint8_t *schedule_instance_id)
{
#define MAX_SCH_INSTANCE_INFO_PROP                                   (2)

    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    char instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    DBP_CONTENT_REQUEST content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT content_result       = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property      = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RES_PROP_VALUE ppvr_result_prop[MAX_SCH_INSTANCE_INFO_PROP]
                                            = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    EMD_PLANNER_PROP pvr_prop_id[MAX_SCH_INSTANCE_INFO_PROP] =
                                                {
                                                    EMD_PLANNER_PROP_CONTENTID,
                                                    EMD_PLANNER_PROP_INSTANCE_ID
                                                };

    PPM_DECLARE_FUNCTION(("PPM_DP_GetScheduleInstanceIdByProgID"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != schedule_instance_id) && (DBP_INVALID_PROGRAM_ID != prog_id))
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_id;
        content_request.filter_content.content_property = &ppvr_property;
        content_request.num_of_req_results = 1;
        content_result.content_res_props = &ppvr_result_prop[0];

        /* Initialize the filter properties */
        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_PROGRAMID,
            prog_id,
            content_request.filter_content.num_of_properties);

        /* Initialize the result properties */
        DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
            content_id,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
            content_request.content_req_prop.num_props);

        DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
            instance_id,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
            content_request.content_req_prop.num_props);

        status = DBP_GetContent(&content_request, &content_result);

        if (( status == DP_API_STATUS_OK ) && ( strlen(content_id) != 0 ))
        {
            /*  Since contentID and instanceID fields are also using MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN ,
                           the same to be configured by projects to atleast double the expected size of
                           contentID/instanceID so that content_identifier(scheduleInstanceID) can fit.
                    */
            if (strlen(instance_id) != 0)
            {
                snprintf((char *)schedule_instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, "%s~%s", content_id ,instance_id);

                PPM_LOG_INFO(("PPM_DP_GetScheduleInstanceIdByProgID: "
                    "contentId[%s] instanceId[%s] scheduleInstanceId[%s]",
                    content_id, instance_id, schedule_instance_id));
            }
            /* Instance id can be NULL. In that case contentID itself will be scheduleInstanceID */
            else
            {
                snprintf((char *)schedule_instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, "%s", content_id);

                PPM_LOG_INFO(("PPM_DP_GetScheduleInstanceIdByProgID: "
                    "contentId[%s] scheduleInstanceId[%s]",
                    content_id, schedule_instance_id));
            }
            status = DP_API_STATUS_OK;
        }
    }

    return SYSTEM_STATUS_TO_PPM_INT_STATUS(status);
}

/* \brief Gives reminder content basic properties from EvoDB */
PPM_INT_STATUS PPM_DP_IsRBEvent(ULONG prog_id, BOOLEAN *is_rb_event)
{
    SYSTEM_STATUS           status                  = DP_API_STATUS_NOT_OK;
#define NUM_PROPS_IS_RB_CONTENT (1)
    DBP_CONTENT_PROPERTY ppvr_res_content[NUM_PROPS_IS_RB_CONTENT]
        = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result = INITIALIZE_DBP_CONTENT_ELEMENT;

    if (NULL != is_rb_event)
    {
        result.num_of_properties = NUM_PROPS_IS_RB_CONTENT;
        result.content_property = &ppvr_res_content[0];

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_IS_REVIEW_BUFFER;

        status = DBP_GetContentProperties(prog_id, &result);

        if (status == DP_API_STATUS_OK)
        {
            *is_rb_event = (BOOLEAN)ppvr_res_content[0].property_value.integer_value;
        }
    }

    return SYSTEM_STATUS_TO_PPM_INT_STATUS(status);
}

/* \brief Gives program id for given Event locator */
PPM_INT_STATUS PPM_DP_GetProgIDFromDVBLocator(_in_ LOCATOR *dvb_event_locator,
    _out_ uint32_t *prog_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_PROGRAMID;
    GENRE_SCH_GRID_EVENT evt_grid_item = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    ULONG event_start_time = 0;
    NDS_TIME evt_time = {0};
    USHORT no_of_properties = 1;

    PPM_DECLARE_FUNCTION(("PPM_DP_GetProgIDFromDVBLocator"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == dvb_event_locator) || (NULL == prog_id))
    {
        PPM_LOG_ERROR(("Invalid Params"));
        return PPM_INT_STATUS_INVALID_PARAMETER;
    }

    /* Need to fetch the event start time from CORE. */
    evt_grid_item.event_name = event_title;
    if (OK == DVBEIM_GetSchGridEventInfo(dvb_event_locator, &evt_grid_item))
    {
        evt_time.mutc = evt_grid_item.event_start_time;
        evt_time.mjd  = evt_grid_item.event_start_day;
        APINdsTimeToAnsiTimeType(&evt_time, &event_start_time);
    }

    int_status =
        PPM_DP_GetNumberPropertiesByEvtRefAndTime(dvb_event_locator,
                                                  event_start_time, &pvr_prop_list,
                                                  &no_of_properties, (ULONG *)prog_id);

    PPM_LOG_INFO(("prog_id = [%d]", *prog_id));

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

PPM_INT_STATUS PPM_DP_GetNumberPropertiesByEvtRefAndTime(
                                            _in_ LOCATOR                        *dvb_loc,
                                            _in_ ULONG                          time_val,
                                            _in_ EMD_PLANNER_PROP               *pvr_prop_list,
                                            _in_ USHORT                         *no_of_properties,
                                            _out_ ULONG                         *int_result_list)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[PPM_DP_PROCESS_TWO_PROP] =
                                                {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[PPM_DP_PROCESS_FIVE_PROP] =
                                                {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    USHORT                      indx, offset = 0;
    PPM_INT_STATUS              int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_DP_GetNumberPropertiesByEvtRefAndTime"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if ((NULL == dvb_loc) ||
            (NULL == pvr_prop_list) ||
            (NULL == int_result_list) ||
            (NULL == no_of_properties) ||
            (0 == *no_of_properties) ||
            (PPM_DP_PROCESS_FIVE_PROP < *no_of_properties))
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = *no_of_properties;
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];

        DBP_UPDATE_PRIV_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_EVENT_REF, &dvb_loc->loc.evt_ref, sizeof(DVB_EVENT_REF),
            content_request.filter_content.num_of_properties);

        if (time_val)
        {
            DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
                EMD_PLANNER_PROP_EVENT_START_TIME, time_val,
                content_request.filter_content.num_of_properties);
        }

        content_request.num_of_req_results = 1;

        /* Assign properties memory */
        for (indx = 0; indx < *no_of_properties; indx++)
        {
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                                            &int_result_list[indx],
                                            offset);
        }

        content_result.content_res_props = &ppvr_result_prop[0];

        status = DBP_GetContent(&content_request, &content_result);

        int_status = SYSTEM_STATUS_TO_PPM_INT_STATUS(status);

    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/* \brief Gives program id for given PPM pamars (internally uses event locator & start time) */
PPM_INT_STATUS PPM_DP_GetProgIDFromReqParams(
                                PPM_INT_PARAMS                 *int_params,
                                uint32_t                       *prog_id)
{
    LOCATOR locator = { 0 };
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_DVB_EVENT_INFO *dvb_event_info = NULL;
    EMD_PLANNER_PROP pvr_prop_list = EMD_PLANNER_PROP_PROGRAMID;
    USHORT no_of_properties = 1;

    PPM_DECLARE_FUNCTION(("PPM_DP_GetProgIDFromReqParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == prog_id))
    {
        PPM_LOG_ERROR(("Invalid Params"));
        return PPM_INT_STATUS_INVALID_PARAMETER;
    }

    if (OK ==
        LPS_API_UTIL_GetLocatorFromCU(int_params->content_identifier,
                                      &locator))
    {
        if (IS_LOCATOR_TYPE_DVB_EVENT(locator.loc_type))
        {
            if ((int_params->common_params != NULL)
                 && (int_params->common_params->dvb_event_info != NULL))
            {
                dvb_event_info = int_params->common_params->dvb_event_info;

                int_status =
                    PPM_DP_GetNumberPropertiesByEvtRefAndTime(&locator,
                                                              dvb_event_info->event_start_time,
                                                              &pvr_prop_list,
                                                              &no_of_properties,
                                                              (ULONG *)prog_id);
            }
            else
            {
                int_status = PPM_DP_GetProgIDFromDVBLocator(&locator, prog_id);
            }
        }
        else if (IS_LOCATOR_TYPE_XTV_EVENT(locator.loc_type))
        {
            /* In case of temp DB, xtv locator will not hold actual prog id,
                 hence getting the prog id from content ID */
            int_status = PPM_DP_GetProgIDFromContentIdentifier(
                int_params->content_identifier, prog_id);
        }
        else
        {
            /* Error */
            PPM_LOG_ERROR(("Not processing this locator type [%d]",
                           locator.loc_type));
        }
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/*\Brief updating the show or hide event from the planner according to the property update*/
PPM_INT_STATUS PPM_DP_SetPlannerShowProp(
                                DBP_CONTENT_ELEMENT            *content_element,
                                uint32_t                           show)
{
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY update_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT update_element = INITIALIZE_DBP_CONTENT_ELEMENT;

    PPM_DECLARE_FUNCTION(("PPM_DP_SetPlannerShowProp"));
    PPM_LOG_FN_ENTRY();

    update_element.content_property = &update_property;

    DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                EMD_PLANNER_PROP_IS_SHOW,
                                show, update_element.num_of_properties);

    /* Update DB entry */
    sstatus =
        DBP_UpdateDVRContent(content_element, &update_element,
                             content_element->num_of_properties);

    int_status = SYSTEM_STATUS_TO_PPM_INT_STATUS(sstatus);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}


#ifdef MSP_DOESNOT_DO_DELETION_FROM_DP_XCATALOG
#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
PPM_INT_STATUS PPM_DP_GetPlannerShowProp(_in_ ULONG     program_id,
                                         _out_ ULONG    *is_show
                                        )
{
    SYSTEM_STATUS               dbp_status;
    PPM_INT_STATUS              ret_status = PPM_INT_STATUS_NOT_OK;
    EMD_PLANNER_PROP            pvr_property_id = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;

    PPM_DECLARE_FUNCTION(("PPM_DP_GetPlannerShowProp"));
    PPM_LOG_FN_ENTRY();

    ppvr_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property.property_value.integer_value = program_id;

    pvr_property_id = EMD_PLANNER_PROP_IS_SHOW;
    content_request.content_req_prop.num_props = 1U;
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_property_id;
    content_request.num_of_req_results = 1U;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &ppvr_property[0];

    ppvr_result_prop.integer_value = is_show;
    content_result.content_res_props = &ppvr_result_prop;

    dbp_status = DBP_GetContent(&content_request,
                                &content_result
                               );
    if(DP_API_STATUS_OK == dbp_status)
    {
        ret_status = PPM_INT_STATUS_OK;
        PPM_LOG_INFO(("program_id = 0x%X, is_show = %d", program_id, *is_show));
    }

    PPM_LOG_FN_EXIT((ret_status));
    return ret_status;
}
#endif
#endif

/* \brief Gives program id for which reminder should be notified firt to application */
PPM_INT_STATUS PPM_DP_GetFirstValidReminder(ULONG *program_id)
{
    SYSTEM_STATUS           status               = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST     content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT      content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP        pvr_prop_id = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    ULONG l_index = 0;
    UBYTE where[PPM_DP_WHERE_QUERY_BUFFER_LENGTH] = {0};

    if(NULL != program_id)
    {
        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Add where condition... */
        PVRDB_AddInt(where, EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE, CU_CONTENT_SOURCE_LOCAL, SQL_AND);
        PVRDB_AddInt(where, EMD_PLANNER_PROP_STRATEGY_REMIND, TRUE, SQL_AND);
        PVRDB_AddInt(where, EMD_PLANNER_PROP_IS_REMINDER_SHOWN, FALSE,NULL);
        l_index = strlen((char *)where);

        /* Add sorting criteria */
        l_index += sprintf((char *)&where[l_index], " order by %s",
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

    return SYSTEM_STATUS_TO_PPM_INT_STATUS(status);
}

/* \brief Gives program id for which reminder should be deleted immediately from planner after expiry */
PPM_INT_STATUS PPM_DP_GetFirstExpiredEvent(ULONG *program_id)
{
    SYSTEM_STATUS           status               = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST     content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT      content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP        pvr_prop_id = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    ULONG l_index = 0;
    UBYTE where[PPM_DP_WHERE_QUERY_BUFFER_LENGTH] = {0};
    ULONG current_ansi_time = 0;
    NDS_TIME curr_time = {0};

    if(NULL != program_id)
    {
        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Add where condition... */
        PVRDB_AddInt(where, EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE, CU_CONTENT_SOURCE_LOCAL, SQL_AND);
        PVRDB_AddInt(where, EMD_PLANNER_PROP_STRATEGY_REMIND, TRUE, SQL_AND);

        l_index = strlen((char *)where);
        APIGetUtcNdsCurrentTime(&curr_time);
        APINdsTimeToAnsiTimeType(&curr_time,&current_ansi_time);
        l_index += sprintf((char *)&where[l_index], "(%s + (%s/1000)) <%ld",
                        (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME),
                        (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_DURATION),
                        current_ansi_time);

        /* Add sorting criteria */
        l_index += sprintf((char *)&where[l_index], " order by %s",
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

    return SYSTEM_STATUS_TO_PPM_INT_STATUS(status);
}

PPM_INT_STATUS PPM_DP_GetPVRContentIdentifier(
                                uint32_t                        prog_id,
                                uint8_t                        *content_identifier)
{
    PPM_INT_STATUS              int_status = PPM_INT_STATUS_NOT_OK;
    STATUS                      status = ERROR;
    SYSTEM_STATUS               sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        dvr_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    EMD_PLANNER_PROP            pvr_prop_list[] = {
                                                    EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE,
                                                    EMD_PLANNER_PROP_CONTENT_URI
                                                  };

    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[sizeof(pvr_prop_list)/sizeof(EMD_PLANNER_PROP)] =
                                                {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    CU_CONTENT_SOURCE           content_src = CU_CONTENT_SOURCE_INVALID;
    /* PPS uri length is not mentioned in spec, however it is a subset of content ID */
    /* So using max content identiofier length, TODO : modify after spec is updated  */
    uint8_t                     uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    CU_PPS_CONTENT_REF          pps_content = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_DP_GetPVRContentIdentifier"));
    PPM_LOG_FN_ENTRY();

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_list[0];

    /* Initialize the filter properties */
    dvr_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    dvr_property.property_value.integer_value = prog_id;

    content_request.num_of_req_results = 1; /* Only one event info */
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &dvr_property;

    DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &content_src,
                                    content_request.content_req_prop.num_props);

    DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop, uri,
                                     MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                     content_request.content_req_prop.num_props);

    content_result.content_res_props = &ppvr_result_prop[0];

    do
    {
        /* param validation */
        if (NULL == content_identifier)
        {
            PPM_LOG_ERROR(("CI memory has to be passed by caller"));
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }
        /* 1. Reset the content identifier set by application */
        memset(content_identifier, 0x00, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        /* 2. Get DB content properties uri and origin type */
        sstatus = DBP_GetContent(&content_request, &content_result);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PPM_LOG_ERROR(("Failed to fetch content from DB for prog_id = [%d]",
                           prog_id));
            break;
        }

        /* 3. Based on origin type create content identifier */
        switch (content_src)
        {
         /* CU prefix PEP */
         case CU_CONTENT_SOURCE_PPS:
            pps_content.prog_id_ref = (unsigned long *)&prog_id;
            pps_content.uri = uri;
            /* Content type is PVR as program ID exists */
            status =
                CU_CreateContentIdentifier(CU_CONTENT_SOURCE_PPS, CU_CONTENT_TYPE_PVR,
                                           &pps_content, content_identifier,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            break;

         /* CU prefix PEL */
         case CU_CONTENT_SOURCE_LOCAL:
            break;
         /* Implement these in future iterations, not required for now */
         /* CU prefix PEM */
         case CU_CONTENT_SOURCE_MRDVR:
         /* CU prefix PEC */
         case CU_CONTENT_SOURCE_CMDC:
         default:
            break;

        }

        if (OK == status)
        {
            int_status = PPM_INT_STATUS_OK;
        }
    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/* \brief Gives program id for given Content ID */
static PPM_INT_STATUS PPM_DP_GetProgIDFromContentIdentifier(
                                            _in_ uint8_t *content_id,
                                            _out_ uint32_t *prog_id)
{
    PPM_INT_STATUS              int_status = PPM_INT_STATUS_OK;
    uint8_t                     uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    CU_CONTENT_SOURCE           source = CU_CONTENT_SOURCE_INVALID;

    PPM_DECLARE_FUNCTION(("PPM_DP_GetProgIDFromContentIdentifier"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (OK != CU_GetContentSource(content_id, &source))
        {
            PPM_LOG_ERROR(("Failed to get content source"));
            int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }

        if (CU_CONTENT_SOURCE_LOCAL == source)
        {
            if (OK !=
                CU_GetContentReference(content_id,
                                       CU_GET_REF_TYPE_PROGRAM_ID, prog_id,
                                       sizeof(*prog_id)))
            {
                PPM_LOG_ERROR(("Failed to get program ID"));
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;
        }

        if (CU_CONTENT_SOURCE_PPS == source)
        {
            if (OK !=
                CU_GetContentReference(content_id,
                                       CU_GET_REF_TYPE_PVR_ITEM_URI, uri,
                                       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
            {
                PPM_LOG_ERROR(("Failed to get URI"));
                int_status = PPM_INT_STATUS_NOT_OK;
                break;
            }

            int_status = PPM_DP_GetProgIDFromPPSUri(uri, prog_id);
        }
    }while(0);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/* \brief Get program id for given PPS content uri */
PPM_INT_STATUS PPM_DP_GetProgIDFromPPSUri(
                                _in_ uint8_t                   *uri,
                                _out_ uint32_t                 *prog_id)
{
    PPM_INT_STATUS              int_status = PPM_INT_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        dvr_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    EMD_PLANNER_PROP            pvr_prop_list[] = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[sizeof(pvr_prop_list)/sizeof(EMD_PLANNER_PROP)] =
                                                {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};

    PPM_DECLARE_FUNCTION(("PPM_DP_GetProgIDFromPPSUri"));
    PPM_LOG_FN_ENTRY();

    if (uri && prog_id)
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_list[0];

        /* Initialize the filter properties */
        dvr_property.pvr_property_id = EMD_PLANNER_PROP_CONTENT_URI;
        dvr_property.property_value.char_value.char_value = uri;
        dvr_property.property_value.char_value.length = strlen((char *)uri);

        content_request.num_of_req_results = 1;
        content_request.filter_content.num_of_properties = 1;
        content_request.filter_content.content_property = &dvr_property;

        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, prog_id,
                                        content_request.content_req_prop.num_props);

        content_result.content_res_props = &ppvr_result_prop[0];

        if (DP_API_STATUS_OK == DBP_GetContent(&content_request, &content_result))
        {
            int_status = PPM_INT_STATUS_OK;
            PPM_LOG_INFO(("prog ID exist for URI : %s", uri));
        }
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

