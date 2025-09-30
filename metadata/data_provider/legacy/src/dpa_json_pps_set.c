/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Data Provider PPS Query
*  Task/Module Name         : DP PPS query
*  File Name                  : dpa_json_pps_set.c
*  Author                      : N Prasad
*  Originated                 : 12-April-2016
*
*  Description               : This file provides the interfaces required by the
*                              clients to interact with the data provider for planner
*
******************************************************************************/



/* ANSI Includes */
#include <stdio.h>
#include <time.h>
#include <stdlib.h>

/* System Includes */
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"


/* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_json.h"

/* VWS Includes */
#include "vws_json.h"
#include "vwss_sp_util.h"
#include "vwss_api_types.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* SDBM Includes */
#include "device.h"
#include "xtvtypes.h"
#include "locator.h"
#include "apisienq.h"
#include "apisvm.h"
#include "sdbm.h"
#include "sdbm_util.h"
#include "sdbm_batdb.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lpsapi_list.h"
#include "lpsapi_series.h"
#include "lps_service.h"

#include "lpsapi_signup.h"
#include "lpsapi_manrec.h"
#include "lpsapi_util.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"


/* DP Includes */
#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_pps_set.h"
#include "dpa_json_pps_internal.h"

/* MH.SI Includes */
#include "apimhsi_event.h"

static SYSTEM_STATUS ProcessBookingRequest(DPA_JSON_REQUEST_PARAMS *request_params,ULONG *ID);
static SYSTEM_STATUS ProcessReminderRequest(DPA_JSON_REQUEST_PARAMS *request_params,ULONG *xtv_id);
static SYSTEM_STATUS ProcessSeriesRequest(DPA_JSON_REQUEST_PARAMS *request_params,ULONG catalog_id);
static SYSTEM_STATUS ParseBookingPayload(DPA_JSON_REQUEST_PARAMS *request_params,DPA_PPS_BOOKINGS_PARAM *booking_param);
static SYSTEM_STATUS ExtractLocatorInfo(UBYTE *content_id,DPA_PPS_BOOKINGS_PARAM *booking_param,BOOLEAN cmdc);
static SYSTEM_STATUS ProcessSheduleBooking(DPA_PPS_BOOKINGS_PARAM *booking_param,ULONG *bookingID);
#ifdef FEATURE_MANUAL_RECORDING
static SYSTEM_STATUS ProcessTBRBooking(DPA_PPS_BOOKINGS_PARAM *booking_param,ULONG *bookingID);
#endif
static SYSTEM_STATUS ProcessReminderBooking(DPA_PPS_BOOKINGS_PARAM *booking_param,ULONG *bookingID);
static SYSTEM_STATUS ProcessSeriesBooking(DPA_PPS_BOOKINGS_PARAM *booking_param,ULONG *bookingID);
#ifdef FEATURE_MANUAL_RECORDING
static void MapManualVWSTBRFrequencyToXTV(char *frequecy,MANUAL_RECORD_FREQUENCY *man_rec_freq);
#endif

SYSTEM_STATUS DPA_JSON_PPSProcessPostRequest(DPA_JSON_REQUEST_PARAMS *request_params,UBYTE *pps_status_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT count=0;
    UBYTE item_id[DPA_HOUSEHOLD_ID_LENGTH]={0};
    ULONG bookingID=0;
    ULONG catalog_id=0;

    DP_DECLARE_FUNCTION("DPA_JSON_PPSProcessPostRequest");
    DP_LOG_FN_ENTRY();
    do
    {
              /*request param validation*/
        if( !(request_params) ||
                !(request_params->path)||
                !(request_params->response_callback) ||
                !(request_params->user_data) ||!(request_params->payload) )
        {
                DP_LOG_ERROR(("invalid request params"));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
        }
        count = DPA_JSON_REQUEST_PATH_PPS_LEN;
        count += DPA_JSON_UTIL_GetWordFromPath((request_params->path + count),item_id,BACKSLASH_DELIMETER);
        if (!strlen((char*)item_id))
        {
            DP_LOG_ERROR(("Invalid Household ID...."));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        else if (STRCMP((char*)(request_params->path + count),DPA_JSON_PPS_PATH_BOOKING))
        {
            if ((status = ProcessBookingRequest(request_params,&bookingID))!= DP_API_STATUS_OK)
            {
                DP_LOG_ERROR(("ProcessBookingRequest failed...."));
                break;
            }
        }
        else if (STRCMP((char*)(request_params->path + count),DPA_JSON_PPS_PATH_REMINDER))
        {
            if ((status = ProcessReminderRequest(request_params,&bookingID))!= DP_API_STATUS_OK)
            {
                DP_LOG_ERROR(("ProcessReminderRequest failed...."));
                break;
            }
        }
        else if (STRNCMP((char*)(request_params->path + count),(char*)DPA_JSON_PPS_PATH_CATALOGUE,DPA_JSON_PPS_PATH_CATALOGUE_LEN))
        {
            count +=  DPA_JSON_PPS_PATH_CATALOGUE_LEN;
            count += DPA_JSON_UTIL_GetWordFromPath((request_params->path + count),item_id,BACKSLASH_DELIMETER);
            catalog_id=atoi((const char*)item_id);
            if (STRCMP((char*)(request_params->path + count),DPA_JSON_PPS_PATH_RECURRENCE))
            {
                if ((status = ProcessSeriesRequest(request_params,catalog_id))!= DP_API_STATUS_OK)
                {
                    DP_LOG_ERROR(("ProcessSeriesRequest failed...."));
                    break;
                }
            }
        }
        else
        {
            DP_LOG_ERROR(("DPA_JSON_PPSProcessPostRequest API not supported...."));
            status = DP_API_STATUS_NOT_SUPPORTED;
        }
     }while(0);
        DP_LOG_FN_EXIT(status);
        return status;
}

static SYSTEM_STATUS ProcessBookingRequest(DPA_JSON_REQUEST_PARAMS *request_params,ULONG *bookingID)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DPA_PPS_BOOKINGS_PARAM booking_param={0};

    DP_DECLARE_FUNCTION("ProcessBookingRequest");
    DP_LOG_FN_ENTRY();

    memset(booking_param.title,'\0',DPA_JSON_TBR_TITLE_LEN);
    strcpy((char *)booking_param.recurrence ,(const char *)DP_PPS_CONTENT_RECURRENCE_NONE);    /*Default will be once*/

    do
    {
              /*request param validation*/
            if(!(request_params) ||
                !(request_params->path)||
                !(request_params->response_callback) ||
                !(request_params->user_data) ||!(request_params->payload) )
            {
                DP_LOG_ERROR(("invalid request params"));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            if((status = ParseBookingPayload(request_params,&booking_param))!= DP_API_STATUS_OK)
            {
                DP_LOG_ERROR(("ParseBookingPayload failed...."));
                break;
            }

            if(booking_param.original_network_id == 0 || booking_param.transport_stream_id ==0 || booking_param.service_id == 0 )
            {
                status= DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
                break;
            }
           /*Determine if the request is TBR or regular booking */
            if(booking_param.TBRendTime  && booking_param.TBRstartTime )
            {
#ifdef FEATURE_MANUAL_RECORDING
                status=ProcessTBRBooking(&booking_param,bookingID);
#else
                DP_LOG_INFO1(("\n Platform does not support TBR"));
                status = DP_API_STATUS_RESOURCE_DOES_NOT_EXIST;
                break;
#endif
            }
            else
            {
                if(booking_param.event_id != 0)
                {
                    status=ProcessSheduleBooking(&booking_param,bookingID);    /* test PPV event,Locked event,future event ,conflict*/
                }
                else
                {
                    status= DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
                }
            }
        }while(0);
    DP_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS ProcessReminderRequest(DPA_JSON_REQUEST_PARAMS *request_params,ULONG *bookingID)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DPA_PPS_BOOKINGS_PARAM booking_param={0};
    DP_DECLARE_FUNCTION("ProcessReminderRequest");
    DP_LOG_FN_ENTRY();

    do
    {
              /*request param validation*/
            if(!(request_params) ||
                !(request_params->path)||
                !(request_params->response_callback) ||
                !(request_params->user_data) ||!(request_params->payload) )
            {
                DP_LOG_ERROR(("ProcessReminderRequest invalid request params"));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            if((status = ParseBookingPayload(request_params,&booking_param))!= DP_API_STATUS_OK)
            {
                DP_LOG_ERROR(("ProcessReminderRequest failed...."));
                break;
            }
            if(booking_param.original_network_id == 0 || booking_param.transport_stream_id ==0 || booking_param.service_id == 0 || booking_param.event_id== 0 )
            {
                status= DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
                DP_LOG_ERROR(("ProcessReminderRequest  Invalid DVB channel\n"));
                break;
            }
            if((status = ProcessReminderBooking(&booking_param,bookingID))!= DP_API_STATUS_OK)
            {
                DP_LOG_ERROR(("ProcessReminderRequest failed...."));
                break;
            }
    }while(0);
    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessSeriesRequest(DPA_JSON_REQUEST_PARAMS *request_params,ULONG catalog_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DPA_PPS_BOOKINGS_PARAM booking_param={0};
    ULONG xtv_signup_id=0;
    DP_DECLARE_FUNCTION("ProcessSeriesRequest");
    DP_LOG_FN_ENTRY();

    strcpy((char *)booking_param.recurrence ,(const char *)DP_PPS_CONTENT_RECURRENCE_SERIES);    /*default value*/
    booking_param.catalog_id=catalog_id;

    do
    {
              /*request param validation*/
            if(!(request_params) ||
                !(request_params->path)||
                !(request_params->response_callback) ||
                !(request_params->user_data) ||!(request_params->payload) )
            {
                DP_LOG_ERROR(("ProcessSeriesRequest invalid request params"));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            if((status = ParseBookingPayload(request_params,&booking_param))!= DP_API_STATUS_OK)
            {
                DP_LOG_ERROR(("ProcessSeriesRequest failed...."));
                break;
            }
            if((status = ProcessSeriesBooking(&booking_param,&xtv_signup_id))!= DP_API_STATUS_OK)
            {
                DP_LOG_ERROR(("ProcessSeriesRequest failed...."));
                break;
            }
    }while(0);
    DP_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS ParseBookingPayload(DPA_JSON_REQUEST_PARAMS *request_params,DPA_PPS_BOOKINGS_PARAM *booking_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    UBYTE locator_str[DPA_PPS_SHEDULEINSTANCE_LEN]={0};
    UBYTE start_time[DPA_JSON_PPS_TIME_STR_LEN]={0};
    UBYTE end_time[DPA_JSON_PPS_TIME_STR_LEN] ={0};

    DP_DECLARE_FUNCTION("ParseBookingPayload");
    DP_LOG_FN_ENTRY();

    json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,(char*)request_params->payload);
    if(json_item)
    {
        if(VWSS_UTIL_GetItemValueFromJSON(json_item, "scheduleInstanceId",locator_str)== VWSS_API_STATUS_OK)
        {
            status=ExtractLocatorInfo(locator_str,booking_param,1);
        }
        else if(VWSS_UTIL_GetItemValueFromJSON(json_item, "dvbEvent",locator_str)== VWSS_API_STATUS_OK)
        {
            status=ExtractLocatorInfo(locator_str,booking_param,0);
        }
        else
        {   /*Is it TBR request*/
            if(VWSS_UTIL_GetItemValueFromJSON(json_item, "channel",locator_str)== VWSS_API_STATUS_OK)  /*Should we consider dvbchannel also?*/
            {
                if(VWSS_UTIL_GetItemValueFromJSON(json_item, "startTime",&start_time)== VWSS_API_STATUS_OK)  /*TBR param*/
                {
                    if(VWSS_UTIL_GetItemValueFromJSON(json_item, "endTime",&end_time)== VWSS_API_STATUS_OK) /*TBR param*/
                    {
                        status=ExtractLocatorInfo(locator_str,booking_param,0);
                        if(status == DP_API_STATUS_OK )
                        {
                            booking_param->TBRstartTime = VWSS_UTIL_GetStringUTCDateTimeInEpochTime((char *)start_time);
                            booking_param->TBRendTime =  VWSS_UTIL_GetStringUTCDateTimeInEpochTime((char *)end_time);
                        }
                    }
                    else
                    {
                        status= DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
                    }
                }
            }
        }
        /*Get other optional parameters*/
        VWSS_UTIL_GetItemValueFromJSON(json_item, "recurrence",booking_param->recurrence);
        VWSS_UTIL_GetItemValueFromJSON(json_item, "keep",&booking_param->keep);
        VWSS_UTIL_GetItemValueFromJSON(json_item, "lock",&booking_param->lock);
        VWSS_UTIL_GetItemValueFromJSON(json_item, "recordingsToKeep",&booking_param->recordingsToKeep);

        VWSS_UTIL_GetItemValueFromJSON(json_item, "title",booking_param->title);

        SYSTEMUTIL_JSON_Item_Delete(json_item);
        if (sysutil_ctx != NULL)
        {
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
                sysutil_ctx = NULL;
        }
        json_item=NULL;
    }
    else
    {
        DP_LOG_ERROR(("ParseBookingPayload VWSS_UTIL_InitSystemUtilJson failed...."));
        status= DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    DP_LOG_FN_EXIT(status);
    return status;

}


static SYSTEM_STATUS ProcessSeriesBooking(DPA_PPS_BOOKINGS_PARAM *booking_param,ULONG *bookingID)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DP_DECLARE_FUNCTION("ProcessSeriesBooking");
    DP_LOG_FN_ENTRY();

    if(CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_RECORD)
    {
        status=DPA_JSON_PPSBookSeries(booking_param,(XSIGNUP_ID*)bookingID,(XTV_BOOKING_TYPE)XTV_BOOKING_TYPE_SERIES);
    }
    else
    {
        status= DP_API_STATUS_NOT_SUPPORTED;
    }
    DP_LOG_FN_EXIT(status);
    return status;

}


static SYSTEM_STATUS ProcessReminderBooking(DPA_PPS_BOOKINGS_PARAM *booking_param,ULONG *xtv_prog_id)
{
        SYSTEM_STATUS status = DP_API_STATUS_OK;
        LOCATOR evt_locator = {0};
        DP_DECLARE_FUNCTION("ProcessReminderBooking");
        DP_LOG_FN_ENTRY();

        DP_LOG_INFO1(("\n ProcessReminderBooking network Id =%04x transportId=%04x serviceId= %04x  eventId %04x\n",
                     booking_param->original_network_id,booking_param->transport_stream_id, booking_param->service_id,booking_param->event_id));

        evt_locator.loc.evt_ref.event_id = booking_param->event_id;
        evt_locator.loc.evt_ref.service_id=booking_param->service_id;
        evt_locator.loc.evt_ref.transport_stream_id=booking_param->transport_stream_id;
        evt_locator.loc.evt_ref.original_network_id=booking_param->original_network_id;
        evt_locator.loc_type =LOCATOR_TYPE_DVB_EVENT;
        status=DPA_JSON_PPSBookSheduleEvent(&evt_locator,xtv_prog_id,(XTV_BOOKING_TYPE)XTV_BOOKING_TYPE_SCHEDULE_REMIND);

        DP_LOG_INFO1(("ProcessReminderBooking xtv_prog_id  %lu \n",xtv_prog_id));
        DP_LOG_FN_EXIT(status);
        return status;
}


static SYSTEM_STATUS ProcessSheduleBooking(DPA_PPS_BOOKINGS_PARAM *booking_param,ULONG *xtv_prog_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LOCATOR evt_locator = {0};
    DP_DECLARE_FUNCTION("ProcessSheduleBooking");
    DP_LOG_FN_ENTRY();
    DP_LOG_INFO1(("\nprocessSheduleBooking network Id =%04x transportId=%04x serviceId= %04x  eventId  %04x\n",
                 booking_param->original_network_id,booking_param->transport_stream_id, booking_param->service_id,booking_param->event_id));
    evt_locator.loc.evt_ref.event_id = booking_param->event_id;
    evt_locator.loc.evt_ref.service_id=booking_param->service_id;
    evt_locator.loc.evt_ref.transport_stream_id=booking_param->transport_stream_id;
    evt_locator.loc.evt_ref.original_network_id=booking_param->original_network_id;
    evt_locator.loc_type =LOCATOR_TYPE_DVB_EVENT;

    if(CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_RECORD)
    {
        status=DPA_JSON_PPSBookSheduleEvent(&evt_locator,xtv_prog_id,(XTV_BOOKING_TYPE)XTV_BOOKING_TYPE_SCHEDULE_RECORD);
    }
    else
    {
        status= DP_API_STATUS_NOT_SUPPORTED;
    }
    DP_LOG_FN_EXIT(status);
    return status;

}

#ifdef FEATURE_MANUAL_RECORDING
static SYSTEM_STATUS ProcessTBRBooking(DPA_PPS_BOOKINGS_PARAM *booking_param,ULONG *xtv_prog_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LOCATOR evt_locator = {0};
    XTV_EVENT_BOOKING_OPTION xtv_booking_option={0};
    XTV_BOOKABLE_EVENT bookable_event = {{0}};
    DP_DECLARE_FUNCTION("ProcessTBRBooking");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("\n processTBRBooking network Id =%04x transportId=%04x serviceId= %04x  TBR start  %ld  TBRend %ld reoccurance %s \n",
                 booking_param->original_network_id,booking_param->transport_stream_id, booking_param->service_id,booking_param->TBRstartTime,booking_param->TBRendTime,booking_param->recurrence));
    evt_locator.loc_type =LOCATOR_TYPE_DVB_SERVICE;
    evt_locator.loc.srv_ref.service_id=booking_param->service_id;
    evt_locator.loc.srv_ref.transport_stream_id=booking_param->transport_stream_id;
    evt_locator.loc.srv_ref.original_network_id=booking_param->original_network_id;

    xtv_booking_option.event_booking_type = XTV_BOOKING_TYPE_MANUAL_RECORD;
    xtv_booking_option.manual_record_option.manual_record_start_time = booking_param->TBRstartTime;
    xtv_booking_option.manual_record_option.manual_record_duration=(booking_param->TBRendTime - booking_param->TBRstartTime)*1000; /*time in msec*/
    xtv_booking_option.manual_record_option.number_of_recordings_on_disk = booking_param->recordingsToKeep;

    if(strlen((const char*)booking_param->title) != 0)
    {
        memcpy((void*)xtv_booking_option.manual_record_option.manual_record_title,(void*)booking_param->title,DPA_JSON_TBR_TITLE_LEN);
    }
    else  /*If user has not provided title  then make title with pseudo_ch_reoccrance  ex-312_DAILY */
    {
        LPSSERVICE_GetDVBServiceInfo(&evt_locator, &bookable_event.service_info);
        /*Default title is channel_recurrence*/
        sprintf((char*)xtv_booking_option.manual_record_option.manual_record_title, "%d%s%s",bookable_event.service_info.pseudo_ch,DPA_JSON_PPS_TBR_DEFAULT_SEPARATOR,booking_param->recurrence);
    }

    MapManualVWSTBRFrequencyToXTV((char*)booking_param->recurrence,(MANUAL_RECORD_FREQUENCY *)&xtv_booking_option.manual_record_option.manual_record_frequency);
    if(CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_RECORD)
    {
        status=DPA_JSON_PPSManualRecordBooking(&xtv_booking_option,&evt_locator,xtv_prog_id);
    }
    else
    {
        status= DP_API_STATUS_NOT_SUPPORTED;
    }

    DP_LOG_FN_EXIT(status);
    return status;

}
#endif


static SYSTEM_STATUS ExtractLocatorInfo(UBYTE *content_id,DPA_PPS_BOOKINGS_PARAM *booking_param,BOOLEAN cmdc)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LONG onid = 0;
    LONG tsid = 0;
    LONG svcid = 0;
    LONG eventid=0;

    DP_DECLARE_FUNCTION("ExtractLocatorInfo");
    DP_LOG_FN_ENTRY();

    /*Find out dvb if instance id contains dvb triplet*/
    if(strstr((const char *)content_id,(const char*)"dvb"))
    {
        if(!cmdc)
        {
            sscanf((const char *)content_id,DVB_SERVICE"%x.%x.%x;%x",(unsigned int *)&onid, (unsigned int *)&tsid,(unsigned int *)&svcid,(unsigned int *)&eventid);
        }
        else
        {
            sscanf((const char *)content_id,DVB_SERVICE"%x.%x.%x.%x",(unsigned int *)&onid, (unsigned int *)&tsid,(unsigned int *)&svcid,(unsigned int *)&eventid);
        }

        booking_param->original_network_id=onid;
        booking_param->transport_stream_id=tsid;
        booking_param->event_id=eventid;
        booking_param->service_id=svcid;

        DP_LOG_INFO1(("ExtractLocatorInfo network Id =%04x transportId=%04x serviceId= %04x  eventId  %04x\n",
                 booking_param->original_network_id,booking_param->transport_stream_id, booking_param->service_id,booking_param->event_id));
    }
    else
    {
        status =DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_MANUAL_RECORDING
static void MapManualVWSTBRFrequencyToXTV(char *frequency,MANUAL_RECORD_FREQUENCY *man_rec_freq)
{
    DP_DECLARE_FUNCTION("MapManualVWSTBRFrequencyToXTV");
    DP_LOG_FN_ENTRY();


    if(strcmp((const char *)frequency,(const char*)DP_PPS_CONTENT_RECURRENCE_NONE) == 0)
    {
        *man_rec_freq=MANUAL_RECORD_FREQUENCY_ONCE;
    }
    else if(strcmp((const char *)frequency,(const char*)DP_PPS_CONTENT_RECURRENCE_DAILY)==0)
    {
        *man_rec_freq=MANUAL_RECORD_FREQUENCY_DAILY;
    }
    else if(strcmp((const char *)frequency,(const char*)DP_PPS_CONTENT_RECURRENCE_WEEKLY)==0)
    {
        *man_rec_freq=MANUAL_RECORD_FREQUENCY_WEEKLY;
    }
    else if(strcmp((const char *)frequency,(const char*)DP_PPS_CONTENT_RECURRENCE_WEEKDAY)==0)
    {
        *man_rec_freq=MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY;
    }
    else if(strcmp((const char *)frequency,(const char*)DP_PPS_CONTENT_RECURRENCE_WEEKEND)==0)
    {
        *man_rec_freq=MANUAL_RECORD_FREQUENCY_WEEKEND;
    }
    else
    {
        *man_rec_freq=MANUAL_RECORD_FREQUENCY_ONCE;
    }

}
#endif


