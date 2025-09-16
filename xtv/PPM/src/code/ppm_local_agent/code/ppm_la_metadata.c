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
 *       File Name    : ppm_la_metadata.c
 *       Author       : Shrinivas Kamath M,
 *       Created      : 07/13/2014 02:32:05 PM
 *       Originated   :
 *       Description  : PPM Local Agent module to fetch and set metadata with PPM
 *
 **************************************************************************************/

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* System common headers */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xsignup.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "content_util.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MSP Headers */
#include "mspif.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_util.h"
#include "lpsapi_signup.h"

/* PPM includes */
#include "apippm.h"
#include "ppm_helper.h"
#include "ppm_internal.h"
#include "ppm_param.h"
#include "ppm_local_agent_param_util.h"
#include "ppm_local_agent_param_map.h"
/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
#include "ppm_la_metadata.h"
#endif

#define IS_LOCATOR_TYPE_DVB_EVENT(loc_type)    ((loc_type == LOCATOR_TYPE_DVB_EVENT) \
                                                || (loc_type == LOCATOR_TYPE_DVB_REF_EVENT) \
                                                || (loc_type == LOCATOR_TYPE_DVB_TS_EVENT))

#define IS_LOCATOR_TYPE_SERVICE(loc_type)      ((loc_type == LOCATOR_TYPE_DVB_SERVICE) \
                                                || (loc_type == LOCATOR_TYPE_DVB_REF_SERVICE) \
                                                || (loc_type == LOCATOR_TYPE_DVB_TS_SERVICE))

#define MAX_TBR_NAME_LENGTH             (EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN)
#define NUM_OF_MONTHS_IN_CALENDAR       12
#define NUM_OF_DAYS_PER_WEEK            7

#define TBR_NAME_SUBSTRING_WEEKLY       "Weekly"
#define TBR_NAME_SUBSTRING_WEEKDAYS     "WeekDays"
#define TBR_NAME_SUBSTRING_WEEKEND      "WeekEnd"
#define TBR_NAME_SUBSTRING_SUN_TO_THU   "SunToThu"
#define TBR_NAME_SUBSTRING_DAILY        "Daily"
#define TBR_NAME_SUBSTRING_SELECT_DAYS  "SelectedDays"

#define TBR_NAME_SUBSTRING_DAY_MON       "Mon"
#define TBR_NAME_SUBSTRING_DAY_TUE       "Tue"
#define TBR_NAME_SUBSTRING_DAY_WED       "Wed"
#define TBR_NAME_SUBSTRING_DAY_THU       "Thu"
#define TBR_NAME_SUBSTRING_DAY_FRI       "Fri"
#define TBR_NAME_SUBSTRING_DAY_SAT       "Sat"
#define TBR_NAME_SUBSTRING_DAY_SUN       "Sun"

#define TBR_NAME_SUBSTRING_MONTH_JAN     "Jan"
#define TBR_NAME_SUBSTRING_MONTH_FEB     "Feb"
#define TBR_NAME_SUBSTRING_MONTH_MAR     "Mar"
#define TBR_NAME_SUBSTRING_MONTH_APR     "Apr"
#define TBR_NAME_SUBSTRING_MONTH_MAY     "May"
#define TBR_NAME_SUBSTRING_MONTH_JUN     "Jun"
#define TBR_NAME_SUBSTRING_MONTH_JUL     "Jul"
#define TBR_NAME_SUBSTRING_MONTH_AUG     "Aug"
#define TBR_NAME_SUBSTRING_MONTH_SEP     "Sep"
#define TBR_NAME_SUBSTRING_MONTH_OCT     "Oct"
#define TBR_NAME_SUBSTRING_MONTH_NOV     "Nov"
#define TBR_NAME_SUBSTRING_MONTH_DEC     "Dec"

static const uint8_t md_cfg_record[] = { PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION,
                                         PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION };

static const uint8_t md_cfg_remind[] = { PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION,
                                         PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION };

static const uint8_t md_cfg_tbr[]    = { PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION,
                                         PPM_API_PARAMETER_TYPE_COLLECTION_TITLE };

static const char * const tbr_wkday[] =
    { TBR_NAME_SUBSTRING_DAY_MON, TBR_NAME_SUBSTRING_DAY_TUE, TBR_NAME_SUBSTRING_DAY_WED, TBR_NAME_SUBSTRING_DAY_THU,
      TBR_NAME_SUBSTRING_DAY_FRI, TBR_NAME_SUBSTRING_DAY_SAT, TBR_NAME_SUBSTRING_DAY_SUN };

static const char * const tbr_month[] =
    { TBR_NAME_SUBSTRING_MONTH_JAN, TBR_NAME_SUBSTRING_MONTH_FEB, TBR_NAME_SUBSTRING_MONTH_MAR, TBR_NAME_SUBSTRING_MONTH_APR,
      TBR_NAME_SUBSTRING_MONTH_MAY, TBR_NAME_SUBSTRING_MONTH_JUN, TBR_NAME_SUBSTRING_MONTH_JUL, TBR_NAME_SUBSTRING_MONTH_AUG,
      TBR_NAME_SUBSTRING_MONTH_SEP, TBR_NAME_SUBSTRING_MONTH_OCT, TBR_NAME_SUBSTRING_MONTH_NOV, TBR_NAME_SUBSTRING_MONTH_DEC };

#ifndef ENABLE_IBSI_SUPPORT
/******************************************************************************
*  Function Name : PPM_LA_MD_SetDVBEventInfo
******************************************************************************/
/*!
*  \brief         This function fetches the DVB event info from EMD and sets with ppm booking request
*
*  \param[in]    int_params - Reference to ppm booking internal params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LA_MD_SetDVBEventInfo(
                                PPM_INT_PARAMS                 *int_params)
{
    GENRE_SCH_GRID_EVENT evt_grid_item = { 0 };
    EXTENDED_EVENT_INFO sch_event_extended_info = { 0 };
    LOCATOR evt_loc = { 0 };
    STATUS status = ERROR;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_DVB_EVENT_INFO ppm_event_info = { 0 };
    PPM_API_PARAMETER api_param = { 0 };
    PPM_API_STRING event_name = { 0 };
    PPM_API_STRING ext_event_desc = { 0 };
    NDS_TIME nds_time = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_LA_MD_SetDVBEventInfo"));
    PPM_LOG_FN_ENTRY();

    do {
        if (NULL == int_params->content_identifier)
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Invalid arg [CI]"));
            break;
        }

        int_status =
            PPM_LA_GetSourceLocatorFromCI(int_params->content_identifier,
                                          &evt_loc);

        if ((PPM_INT_STATUS_OK != int_status)
            || !(IS_LOCATOR_TYPE_DVB_EVENT(evt_loc.loc_type)))
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Unable to get DVB event locator from CI [%s]",
                           int_params->content_identifier));
            break;
        }

        status = DVBEIM_GetSchGridEventInfo(&evt_loc, &evt_grid_item);

        if (OK != status)
        {
            int_status = PPM_INT_STATUS_INVALID_CONTENT;
            PPM_LOG_ERROR(("Unable to get event info"));
            break;
        }

        status = DVBEIM_GetExtendedEventInfo(&evt_loc, &sch_event_extended_info);
        if (OK != status)
        {
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Unable to get extended event info"));
            break;
        }

        /* Update PPM params */
        ppm_event_info.event_duration = evt_grid_item.event_duration;
        ppm_event_info.rating = evt_grid_item.event_rating;
        ppm_event_info.content = evt_grid_item.event_content;
        ppm_event_info.genre = evt_grid_item.event_genre;
        ppm_event_info.event_start_time = evt_grid_item.event_start_time;

        nds_time.mjd = evt_grid_item.event_start_day;
        nds_time.mutc = evt_grid_item.event_start_time;

        /*In case of some of the ISDBT events, start time and duration can be undecided. In that
           case we should not do conversion */
        if (nds_time.mutc != 1 /* UNDECIDED_TIME */)
        {
            APINdsTimeToAnsiTimeType(&nds_time,
                                     (ULONG *)&(ppm_event_info.event_start_time));
        }
        else
        {
            ppm_event_info.event_start_time = 1; /* UNDECIDED_TIME */
        }

        event_name.pString = sch_event_extended_info.event_title;
        event_name.string_len = sch_event_extended_info.event_title_length;
        ppm_event_info.event_name = &event_name;

        ext_event_desc.pString = sch_event_extended_info.event_synopsis;
        ext_event_desc.string_len = sch_event_extended_info.event_synopsis_length;
        ppm_event_info.ext_event_desc = &ext_event_desc;

        api_param.parameter_type = PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION;
        api_param.params.dvb_event_info = &ppm_event_info;

        int_status = PPM_PARAM_CopyParam(&api_param, int_params);

    } while (false);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

#else
static PPM_INT_STATUS PPM_LA_MD_SetDVBEventInfoFromIBSIDatabase(
                                PPM_INT_PARAMS                 *int_params)
{
    DVB_EVENT_IBSI_BOOKING_INFO  event_info = { 0 };
    EXTENDED_EVENT_INFO sch_event_extended_info = { 0 };
    LOCATOR evt_loc = { 0 };
    STATUS status = ERROR;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_IBSI_EVENT_INFO ppm_event_info = { 0 };
    PPM_API_PARAMETER api_param = { 0 };
    PPM_API_STRING event_name = { 0 };
    PPM_API_STRING ext_event_desc = { 0 };
    NDS_TIME nds_time = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_LA_MD_SetDVBEventInfoFromIBSIDatabase"));
    PPM_LOG_FN_ENTRY();

    do {
        if (NULL == int_params->content_identifier)
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Invalid arg [CI]"));
            break;
        }

        int_status =
            PPM_LA_GetSourceLocatorFromCI(int_params->content_identifier,
                                          &evt_loc);

        if ((PPM_INT_STATUS_OK != int_status)
            || !(IS_LOCATOR_TYPE_DVB_EVENT(evt_loc.loc_type)))
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Unable to get DVB event locator from CI [%s]",
                           int_params->content_identifier));
            break;
        }
        status = DVBEIM_GetEventInfoByEventLocator(&evt_loc, &event_info);

        /* Update PPM params */
        ppm_event_info.start_date_time = event_info.start_date_time;
        ppm_event_info.duration = event_info.duration;
        ppm_event_info.event_rating = event_info.event_rating;
        ppm_event_info.genre = event_info.genre;
        ppm_event_info.sub_genre = event_info.sub_genre;
        ppm_event_info.flags = event_info.flags;
        ppm_event_info.epg_info_bits = event_info.epg_info_bits;
        ppm_event_info.content_id = event_info.content_id;
        ppm_event_info.content_id_expiry_date = event_info.content_id_expiry_date;
        ppm_event_info.group_type = event_info.group_type;
        ppm_event_info.group_id = event_info.group_id;
        ppm_event_info.group_id_expiry_date = event_info.group_id_expiry_date;
        if(event_info.event_name_length > PPM_MAX_EVENT_TITLE_LEN)
        {
            ppm_event_info.event_name_length = PPM_MAX_EVENT_TITLE_LEN ;
        }
        else
        {
            ppm_event_info.event_name_length = event_info.event_name_length ;
        }
        if(event_info.event_description_length > PPM_MAX_SYNOPSIS_SIZE)
        {
            ppm_event_info.event_description_length = PPM_MAX_SYNOPSIS_SIZE;
        }
        else
        {
            ppm_event_info.event_description_length = event_info.event_description_length;
        }
        if(event_info.event_name_length > 0)
        {
           memcpy(ppm_event_info.event_name, event_info.event_name, ppm_event_info.event_name_length);
        }
        if(event_info.event_description_length > 0)
        {
           memcpy(ppm_event_info.event_description, event_info.event_description, ppm_event_info.event_description_length);
        }
        api_param.parameter_type = PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION;
        api_param.params.ibsi_event_info= &ppm_event_info;

        int_status = PPM_PARAM_CopyParam(&api_param, int_params);

    } while (false);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

#endif
/**************************************** **************************************
*  Function Name : PPM_LA_MD_SetServiceInfo
******************************************************************************/
/*!
*  \brief         This function fetches the Service info from Service DB(EMD) and sets
*                   with ppm booking request
*
*  \param[in]    int_params - Reference to ppm booking internal params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LA_MD_SetServiceInfo(
                                PPM_INT_PARAMS                 *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    LOCATOR locator = { 0 };
    LOCATOR temp_loc = { 0 };
    EPG_SERVICE_INFO epg_serv_info = {{ 0 }};
    USHORT service_name_length = MAX_DVB_TITLE;
    UBYTE service_name[MAX_DVB_TITLE + 1] = {0};
    STATUS status = ERROR;
    PPM_API_PARAMETER api_param = { 0 };
    PPM_API_SERVICE_INFO ppm_service_info = { 0 };
    PPM_API_STRING ppm_service_name = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_LA_MD_GetEventInfo"));
    PPM_LOG_FN_ENTRY();

    do {
        if (NULL == int_params->content_identifier)
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Invalid arg [CI]"));
            break;
        }

        int_status =
            PPM_LA_GetSourceLocatorFromCI(int_params->content_identifier,
                                          &locator);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to get service locator from CI [%s]",
                           int_params->content_identifier));
            break;
        }

        if (IS_LOCATOR_TYPE_DVB_EVENT(locator.loc_type))
        {
            /* convert event locator to service locator */
            memcpy(&temp_loc, &locator, sizeof(LOCATOR));
            memset(&locator, 0x00, sizeof(LOCATOR));

            locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            locator.loc.srv_ref.service_id =
                                temp_loc.loc.evt_ref.service_id;
            locator.loc.srv_ref.transport_stream_id =
                                temp_loc.loc.evt_ref.transport_stream_id;
            locator.loc.srv_ref.original_network_id =
                                temp_loc.loc.evt_ref.original_network_id;
        }
        else if (IS_LOCATOR_TYPE_SERVICE(locator.loc_type))
        {
            /*  */
            int_status = PPM_INT_STATUS_OK;
            PPM_LOG_INFO(("GOT service locator from CI [%s]"));
        }
        else
        {
            /*  */
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Unable to get service locator from CI [%s]",
                            int_params->content_identifier));
        }

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to get service locator from CI [%s]",
                           int_params->content_identifier));
            break;
        }

        status =
            SERVICEQUERY_GetEPGServiceInfo(0U /*FIND_TYPE_SERVICE_LOCATOR*/,
                                           &locator, NULL, FALSE, &epg_serv_info);

        status |=
            ENGAPIDvbSimGetServiceName(&locator, &service_name, &service_name_length);

        if (OK != status)
        {
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Unable to get service info"));
            break;
        }

        ppm_service_info.service_type = (uint8_t)epg_serv_info.serv_type;
        ppm_service_info.channel_number = epg_serv_info.pseudo_ch;
        ppm_service_info.is_radio_service = false;

        if ((epg_serv_info.serv_type == SRVC_TYPE_DIGITAL_RADIO) ||
            (epg_serv_info.serv_type == SRVC_TYPE_FM_RADIO))
        {
            ppm_service_info.is_radio_service = true;
        }

        switch (epg_serv_info.serv_type)
        {
        case SRVC_TYPE_AVC_HD_DIGITAL_TV:
            ppm_service_info.resolution_type =
                PPM_API_STREAM_DEFINITION_TYPE_HD_VIDEO;
            break;

        case SRVC_TYPE_3D_HD_DIGITAL_TV:
            ppm_service_info.resolution_type =
                PPM_API_STREAM_DEFINITION_TYPE_3D_VIDEO;
            break;

        default:
            ppm_service_info.resolution_type =
                PPM_API_STREAM_DEFINITION_TYPE_SD_VIDEO;
            break;
        }

        ppm_service_name.pString = service_name;
        ppm_service_name.string_len = service_name_length;
        ppm_service_info.service_name = &ppm_service_name;

        api_param.parameter_type = PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION;
        api_param.params.service_info = &ppm_service_info;

        int_status = PPM_PARAM_CopyParam(&api_param, int_params);
    } while (false);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

static PPM_INT_STATUS FormTBRTitle(PPM_INT_PARAMS *int_params,
    UBYTE **title_ref)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS  sysutil_status = SYSTEMTIME_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE time_to_convert = 0;
    char *frequency_as_str = NULL;
    SYSTEMTIME_CLOCK_CALENDAR clockcalendar = {0};
    PPM_API_SERVICE_INFO *service_info = NULL;

    PPM_DECLARE_FUNCTION(("FormTBRTitle"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params->common_params) || (NULL == int_params->req_params.add->tbr_info))
    {
        return int_status;
    }

    service_info = int_params->common_params->service_info;

    /* Considering given time is UTC */
    time_to_convert = int_params->req_params.add->tbr_info->start_date_time;
    sysutil_status = SYSTEMTIME_UtcToLocal(&time_to_convert);

    if (SYSTEMTIME_STATUS_OK == sysutil_status)
    {
        sysutil_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(
                            time_to_convert, &clockcalendar);

        /* Just to avoid exceeding array boundary , month values starts with Jan-1,Feb-2,...
         * weekdays values starts with mon-0, tue-1
         */
        if ((clockcalendar.month > NUM_OF_MONTHS_IN_CALENDAR)
            || (clockcalendar.month == 0)
            || (clockcalendar.day_of_week >= NUM_OF_DAYS_PER_WEEK))
        {
             sysutil_status = SYSTEMTIME_STATUS_OUT_OF_RANGE;
        }
    }

    if ((NULL != int_params->req_params.add->tbr_info)
        && (NULL != service_info) && (SYSTEMTIME_STATUS_OK == sysutil_status))
    {
        if (PPM_API_BOOKING_RECURRENCE_MULTIPLE == int_params->req_params.add->booking_recurrence)
        {

            switch(int_params->req_params.add->tbr_info->time_freq_info.time_frequency_type)
            {
                case PPM_API_TBR_FREQUENCY_TYPE_WEEKLY:
                    frequency_as_str = TBR_NAME_SUBSTRING_WEEKLY;
                    break;

                case PPM_API_TBR_FREQUENCY_TYPE_MONDAY_TO_FRIDAY:
                    frequency_as_str = TBR_NAME_SUBSTRING_WEEKDAYS;
                    break;

                case PPM_API_TBR_FREQUENCY_TYPE_DAILY:
                    frequency_as_str = TBR_NAME_SUBSTRING_DAILY;
                    break;

                case PPM_API_TBR_FREQUENCY_TYPE_WEEKEND:
                    frequency_as_str = TBR_NAME_SUBSTRING_WEEKEND;
                    break;

                case PPM_API_TBR_FREQUENCY_TYPE_SUNDAY_TO_THURSDAY:
                    frequency_as_str = TBR_NAME_SUBSTRING_SUN_TO_THU;
                    break;

                case PPM_API_TBR_FREQUENCY_TYPE_SELECT_DAYS:
                    frequency_as_str = TBR_NAME_SUBSTRING_SELECT_DAYS;
                    break;

                default:
                    PPM_LOG_ERROR(("Undefined frequency type"));
                    break;
            }

            if (NULL != frequency_as_str)
            {
                /* Format : "PChNo_Wdy_ddmmm_freq" =>"Example : "105_Mon_18Aug_Daily" */
                APISprintf(CHARSET_ANSI, title_ref, (UBYTE *)"%d_%s_%d%s_%s", service_info->channel_number,
                    tbr_wkday[clockcalendar.day_of_week], clockcalendar.day, tbr_month[(clockcalendar.month - 1)], frequency_as_str);

                int_status = PPM_INT_STATUS_OK;
            }
        }
        else if (PPM_API_BOOKING_RECURRENCE_SINGLE == int_params->req_params.add->booking_recurrence)
        {
            /* Format : "PChNo_hh:mm_Wdy_ddmmm" =>"Example : "105_21:45_Mon_18Aug" */
            APISprintf(CHARSET_ANSI, title_ref, (UBYTE *)"%d_%2d:%2d_%s_%d%s", service_info->channel_number, clockcalendar.hour,
                clockcalendar.minute, tbr_wkday[clockcalendar.day_of_week], clockcalendar.day, tbr_month[(clockcalendar.month - 1)]);

            int_status = PPM_INT_STATUS_OK;
        }
    }
    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LA_MD_SetTitle
******************************************************************************/
/*!
*  \brief To set TBR booking title
*
*
*  \param[in_out] int_params - Reference to ppm booking internal params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LA_MD_SetTitle(
                                PPM_INT_PARAMS                 *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_PARAMETER api_param = { 0 };
    UBYTE title[MAX_TBR_NAME_LENGTH] = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_LA_MD_SetTitle"));
    PPM_LOG_FN_ENTRY();

    if (!PPM_PMASK_CHECK(int_params->pmask,
                         PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION))
    {
        PPM_LOG_ERROR(("Service Information is not set"));
    }
    else
    {
        if (PPM_API_BOOKING_STRATEGY_TIMEBASE == int_params->req_params.add->booking_strategy)
        {
           int_status = FormTBRTitle(int_params, &title);
           if (PPM_INT_STATUS_OK == int_status)
            {
                api_param.params.collection_title.pString = title;
                APIStrLen(title, (USHORT *)&api_param.params.collection_title.string_len);

                /* Set title PARAM with PPM for both single/recurrence TBR booking */
                api_param.parameter_type = PPM_API_PARAMETER_TYPE_COLLECTION_TITLE;
                int_status = PPM_PARAM_CopyParam(&api_param, int_params);
            }
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LA_MD_SetParam
******************************************************************************/
/*!
*  \brief         This function fetches the metadata from Service/Event DB(EMD) and sets
*                   with ppm booking request
*
*  \param[in]    type - type of meta data required to set.
*  \param[in]    int_params - Reference to ppm booking internal params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LA_MD_SetParam(PPM_API_PARAMETER_TYPE type, PPM_INT_PARAMS *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LA_MD_SetParam"));
    PPM_LOG_FN_ENTRY();

    switch (type)
    {
     case PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION:
#ifndef ENABLE_IBSI_SUPPORT
    int_status = PPM_LA_MD_SetDVBEventInfo(int_params);
#else
    int_status = PPM_LA_MD_SetDVBEventInfoFromIBSIDatabase(int_params);
#endif
        break;
     case PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION:
        int_status = PPM_LA_MD_SetServiceInfo(int_params);
        break;
     case PPM_API_PARAMETER_TYPE_COLLECTION_TITLE:
        int_status = PPM_LA_MD_SetTitle(int_params);
        break;

     default:
        int_status = PPM_INT_STATUS_NOT_OK;
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_LA_MD_SetParam
******************************************************************************/
/*!
*  \brief         This function checks whether service/event metadata sets with ppm booking request
*                   params, if no then triggers to fetch and set the required data
*
*  \param[in]    md_cfg -
*  \param[in]    length -
*  \param[in_out]    int_params -
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LA_MD_Set(uint8_t *md_cfg, uint32_t length, PPM_INT_PARAMS *int_params)
{
    uint32_t idx = 0;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_LA_MD_Set"));
    PPM_LOG_FN_ENTRY();

    /* Check if metata data is available to execute request*/
    for (idx = 0; idx < length; idx++)
    {
        if (!PPM_PMASK_CHECK(int_params->pmask, md_cfg[idx]))
        {
            int_status = PPM_LA_MD_SetParam(md_cfg[idx], int_params);
        }

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to set param type [%d]", md_cfg[idx]));
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

static PPM_INT_STATUS getMDConfig(
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                uint8_t                       **md_cfg,
                                uint32_t                       *len)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("getMDConfig"));
    PPM_LOG_FN_ENTRY();

    /* static function, so param validation not done */
    switch (xtv_booking_type)
    {
     case XTV_BOOKING_TYPE_SCHEDULE_RECORD:
     case XTV_BOOKING_TYPE_SERIES:
        *md_cfg = md_cfg_record;
        *len = NELEMENTS(md_cfg_record);
        PPM_LOG_INFO(("returning cfg SCHEDULE_RECORD"));
        break;

     case XTV_BOOKING_TYPE_SCHEDULE_REMIND:
     case XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND:
        *md_cfg = md_cfg_record;
        *len = NELEMENTS(md_cfg_record);
        PPM_LOG_INFO(("returning cfg SCHEDULE_REMIND / AUTO_TUNE_REMIND"));
        break;

     case XTV_BOOKING_TYPE_MANUAL_RECORD:
        *md_cfg = md_cfg_tbr;
        *len = NELEMENTS(md_cfg_tbr);
        PPM_LOG_INFO(("returning cfg MANUAL_RECORD"));
        break;
     default:
        int_status = PPM_INT_STATUS_NOT_OK;
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_LA_MD_SetMetaDataParams
******************************************************************************/
/*!
*  \brief         This function checks whether service/event metadata sets with ppm booking request
*                   params, if no then triggers to fetch and set the required data
*
*  \param[in_out]    int_params - Reference to ppm booking internal params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LA_MD_SetMetaDataParams(PPM_INT_PARAMS *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    uint8_t *md_cfg = NULL;
    uint32_t len = 0;

    PPM_DECLARE_FUNCTION(("PPM_LA_MD_SetMetaDataParams"));
    PPM_LOG_FN_ENTRY();

    if (NULL == int_params)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("Invalid arg"));
        return int_status;
    }

    int_status = PPM_LA_GetXTVBookingType(int_params, &xtv_booking_type);

    int_status = getMDConfig(xtv_booking_type, &md_cfg, &len);

    int_status =
        PPM_LA_MD_Set(md_cfg, len, int_params);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

