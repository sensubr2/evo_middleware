/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       :
*  File Name              : eitdb_norm.c
*  Author                 : Abhijit Pal
*  Originated             :
*
*  Description            : This file provides the definition of EITDB interfaces.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/


/*Standard includes*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "cmi_cmm.h"
#include "eitdb_norm.h"
#include "tv_core.h"
#include "ucos.h"
#include "rtc.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "dbconfig.h"
#include "systemstring.h"
#include "apisienq.h"
#include "device.h"
#include "apisvm.h"
#include "oob.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "cal_sienq.h"

#ifdef ENABLE_EMD_SUPPORT
#include "sqlite3.h"
#endif

/*extern declarations*/
extern PARTITION_TAG f_epgcont_partition_tag;

/*defines*/
#define EVENT_MATCHED                                  0   /*Used to check if two events have matched or not*/
#define MAX_NUM_OF_CLIENT_SUPPORTED                    1   /*As of now only EPG container*/
#define MAX_SESSION_PER_CLIENT                         1   /*As of now only one session will be supported per client*/
#define MAX_NUM_OF_SESSION                             MAX_NUM_OF_CLIENT_SUPPORTED * MAX_SESSION_PER_CLIENT
#define ISO8601_UTC_TIME_LENGTH                        20  /*Format "YYYY-MM-DDThh:mm:ssZ"*/
#define EVENT_ID_SEARCH_PRESENT                        0x01
#define CHANNEL_ID_SEARCH_PRESENT                      0x02
#define MAX_NUM_OF_EITSC_SERVICES                      NUM_OF_EIT_SC_SUB_TABLES
#define SERVICE_REF_PARAMS                             3
#define EVENT_REF_PARAMS                               4
#define MAX_ISO_8601_TIME_BUFFER_LEN                   (25)
#define PARAMS_HAVING_START_AND_END_TIME_WITH_PARANTH  9 /*((Start Time <operator> <value>) &&/||(End Time <operator> <value>))*/
#define PARAMS_HAVING_START_OR_END_TIME_WITH_PARANTH   3 /*(Start Time <operator> <value>)*/
#define PARAMS_HAVING_START_AND_END_TIME               7 /*(Start Time <operator> <value>) &&/||(End Time <operator> <value>)*/
#define PARAMS_HAVING_START_OR_END_TIME                1 /*Start Time <operator> <value>*/

/*static decalartions*/
static UBYTE event_name[MAX_DVB_TITLE];
static UBYTE service_name[MAX_DVB_SERVICE_NAME];
static UBYTE synopsis[MAX_DVB_SYNOPSIS];
static UBYTE extended_synopsis[MAX_EVENT_EXTENDED_SYNOPSIS];
static EITDB_EVENT_INFO current_eitdb_event_info;
static EITDB_CLIENT eitdb_client_list[MAX_NUM_OF_CLIENT_SUPPORTED];
static EITDB_SESSION_DATA eitdb_session_list[MAX_NUM_OF_SESSION];

#ifndef ENABLE_EMD_SUPPORT
static SERVICE_REF eitdb_svc_list[MAX_NUM_OF_EITSC_SERVICES];
static ULONG eitdb_num_of_services;
static ULONG max_num_of_services;

static OS_EVENT *eitdb_servlist_mutex;

#define SIZE_OF_RESULT_ITEM     sizeof(USHORT)
#define IS_SAME_EVENT(X)        memcmp(X,&current_eitdb_event_info.event_ref,sizeof(DVB_EVENT_REF)) == EVENT_MATCHED
#else
static SERVICE_REF eitdb_default_service;

#define SIZE_OF_RESULT_ITEM     sizeof(sqlite_int64)
#define IS_SAME_EVENT(X)        *((sqlite_int64 *)X) == current_eitdb_event_info.row_id
#endif

/*typedefs*/
/*These functions are for sort when event search is performed*/
typedef int (*CompareFunction)(const void *,const void *);

/*Static function declarations*/
static STATUS ValidateStartTimeOperator(EITDB_PARAMBAG *start_time,BOOLEAN start_and_end_time_present);

static STATUS ValidateEndTimeOperator(EITDB_PARAMBAG *end_time);

static STATUS VerifyISO8601UTCTime(UBYTE *iso_time);

static STATUS ValidateStartTimeandEndTime(EITDB_PARAMBAG *p_search_param,ULONG search_idx,ULONG max_search_idx);

static int CompareEventAscStartTime(const void *first_event,const void *second_event);

static int CompareEventDescStartTime(const void *first_event,const void *second_event);

/*Extern function declarations*/
extern STATUS GetEITDBEventInfoByEventId(void *event_id,EITDB_EVENT_INFO *event_info);

extern STATUS GetEITDBInBandEvents(EITDB_WINDOW_REQ *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
                                   UBYTE event_pf,BOOLEAN fetch_all_events,BOOLEAN include_end_time,
                                   ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_id_list);

extern STATUS GetEITDBInBandAllEvents(EITDB_WINDOW_REQ  *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
                                      ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_id_list);

extern void FindEITDBInBandEventInEventList(EITDB_EVENT_SEARCH_LIST *search_event_list,ULONG no_of_events, ULONG *total_num_events);

extern STATUS IsSearchableProperty(EITDB_EVENT_PROPERTY prop_id);

STATUS DvbStringLength(const UBYTE *string, USHORT *length);

STATUS EITDB_ConvertEncTypeDVBToUTF8( UBYTE* dest_string, UBYTE* src_string, USHORT src_length, USHORT dest_buffer_len);
/*End of declarations*/


/*******************************************************************************
 *  Function Name : EITDB_Init
 *  Description   : Initializes the global structure 'current_eitdb_event_info' string members with static arrays
 *                  Called while initializing EPG Container
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EITDB_Init()
{
    EITDB_FUNC_ENTRY();
    current_eitdb_event_info.event_name = event_name;
    current_eitdb_event_info.service_name = service_name;
    current_eitdb_event_info.synopsis = synopsis;
    current_eitdb_event_info.extended_synopsis = extended_synopsis;
    EITDB_FUNC_EXIT(OK);
}

/*Function definitions for maintaining and accessing the EITDB service list*/
/*******************************************************************************
 *  Function Name : InitEITDBSvcList
 *  Description   : Initializes the maximum number of services that can be stored
 *                  in the EITDB service list
 *
 *  Parameters    : [in]num_of_services => Maximum number of services to store
 *                                         in EITDB service list
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void InitEITDBSvcList(_in_ ULONG num_of_services)
{
#ifndef ENABLE_EMD_SUPPORT
    EITDB_FUNC_ENTRY();

    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Max number of EITSC services: %lu",num_of_services));
    max_num_of_services = num_of_services;
    eitdb_servlist_mutex = OSSemCreate(1);
    if(eitdb_servlist_mutex)
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EITDB service mutex initialized"));
    }
    EITDB_FUNC_EXIT(OK);
#endif
}

/*******************************************************************************
 *  Function Name : AddToEITDBSvcList
 *  Description   : Adds the service ref provided to EITDB service list
 *
 *  Parameters    : [in]*serv_ref => Service reference to add to service list
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void AddToEITDBSvcList(_in_ SERVICE_REF *serv_ref)
{
#ifndef ENABLE_EMD_SUPPORT
    UBYTE err;
    EITDB_FUNC_ENTRY();

    if(eitdb_servlist_mutex)
    {
        OSSemPend(eitdb_servlist_mutex,OS_NO_TIMEOUT,&err);
        if(eitdb_num_of_services < max_num_of_services)
        {
           memcpy(eitdb_svc_list + eitdb_num_of_services,serv_ref,sizeof(SERVICE_REF));
           eitdb_num_of_services++;
        }
        OSSemPost(eitdb_servlist_mutex);
    }
    else
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EITDB service mutex uninitialized. Not adding service"));
    }
    EITDB_FUNC_EXIT(OK);
#endif
}

/*******************************************************************************
 *  Function Name : GetNumberOfEITDBServicesAdded
 *  Description   : Get the total number of services added to service list
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Total number of services in EITDB service list
 ******************************************************************************/
ULONG GetNumberOfEITDBServicesAdded(EITDB_NUM_OF_SERVICES *serv_num_details)
{
    ULONG num_of_services = 0;
#ifndef ENABLE_EMD_SUPPORT
    UBYTE err;

    EITDB_FUNC_ENTRY();

    if(eitdb_servlist_mutex)
    {
        OSSemPend(eitdb_servlist_mutex,OS_NO_TIMEOUT,&err);
        serv_num_details->num_si_services = eitdb_num_of_services;
        num_of_services += serv_num_details->num_si_services;
        OSSemPost(eitdb_servlist_mutex);
    }
    else
    {
        serv_num_details->num_si_services = 0;
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EITDB service mutex uninitialized. Not adding service from SI"));
    }

#ifdef IP_CMDC_SI_CLIENT
    serv_num_details->num_non_si_services = Eitsc_GetNumServices();
    num_of_services += serv_num_details->num_non_si_services;
#endif

    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Services present in EITDB service list: %lu",num_of_services));
    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Breakup: SI=> %lu, Non-SI=> %lu",serv_num_details->num_si_services,
                                                                                               serv_num_details->num_non_si_services));
    EITDB_FUNC_EXIT(OK);
#else
    serv_num_details->num_si_services = 1;
    serv_num_details->num_non_si_services = 0;
    num_of_services = serv_num_details->num_si_services +
            serv_num_details->num_non_si_services;
#endif
    return num_of_services;
}

/*******************************************************************************
 *  Function Name : FillEITDBServiceListParams
 *  Description   : Fill parambag list with the service refs from EITDB service list
 *
 *  Parameters    : [out]*svc_list_parambag => Parambag list which needs to be filled
 *                  [in]num_of_services => Number of services to be filled in the paramabag list
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void FillEITDBServiceListParams(_out_ EITDB_PARAMBAG *svc_list_parambag,_in_ EITDB_NUM_OF_SERVICES *serv_num_details)
{
    EITDB_FUNC_ENTRY();
#ifndef ENABLE_EMD_SUPPORT
    ULONG service_idx = 0;
#ifdef IP_CMDC_SI_CLIENT
    SERVICE_REF *serv_ref;
#endif

    for(;service_idx < serv_num_details->num_si_services;service_idx++)
    {
        svc_list_parambag->prop_id = E_EVENT_PROP_SERVICE_ID;
        svc_list_parambag->data.aggr_data.pData = (void *)(eitdb_svc_list + service_idx);
        svc_list_parambag++;
    }

#ifdef IP_CMDC_SI_CLIENT
    service_idx = 0;
    for(;service_idx < serv_num_details->num_non_si_services;service_idx++)
    {
        serv_ref = Eitsc_GetServiceRef(service_idx);
        if(serv_ref != NULL)
        {
            svc_list_parambag->prop_id = E_EVENT_PROP_SERVICE_ID;
            svc_list_parambag->data.aggr_data.pData = (void *)serv_ref;
            svc_list_parambag++;
        }
    }
#endif
#else
    memset(&eitdb_default_service, 0x00, sizeof(SERVICE_REF));

    svc_list_parambag->prop_id = E_EVENT_PROP_SERVICE_ID;
    svc_list_parambag->data.aggr_data.pData = (void *)&eitdb_default_service;
    svc_list_parambag++;
#endif
    EITDB_FUNC_EXIT(OK);
}

/*******************************************************************************
 *  Function Name : GetEITDBServiceRef
 *  Description   : Returns the service reference of the service indicated by
 *                  service_idx from EITDB service list
 *
 *  Parameters    : [in]service_idx => The service in the EITDB service list
 *                                     whose service refs is enquired
 *  Changes       :
 *  Returns       : Service reference of the indexed service
 ******************************************************************************/
SERVICE_REF *GetEITDBServiceRef(_in_ ULONG service_idx,EITDB_NUM_OF_SERVICES *num_serv_breakup)
{
    SERVICE_REF *serv_ref = NULL;

    EITDB_FUNC_ENTRY();
#ifndef ENABLE_EMD_SUPPORT
    if(service_idx < num_serv_breakup->num_si_services)
    {
        serv_ref = eitdb_svc_list + service_idx;
    }

#ifdef IP_CMDC_SI_CLIENT
    service_idx -= num_serv_breakup->num_si_services;
    if(service_idx < num_serv_breakup->num_non_si_services)
    {
        serv_ref = Eitsc_GetServiceRef(service_idx);
    }
#endif
#else
    memset(&eitdb_default_service, 0x00, sizeof(SERVICE_REF));

    serv_ref = &eitdb_default_service;
#endif
    EITDB_FUNC_EXIT(serv_ref);
    return serv_ref;
}
/*End of function definitions for maintaining and accessing the EITDB service list*/


/*******************************************************************************
 *  Function Name : FindSearchParamsIndex
 *  Description   : Calculates the number of services,events and position of
 *                  start time and end time in the search query
 *
 *  Parameters    : [in]*search_param => The search query in form of paramabag
 *                  [in]num_of_params => Total number of params in parambag
 *                  [out]*no_of_services => Number of services present in the search query
 *                  [out]*no_of_events => Number of events present in the search query
 *                  [out]*start_time_index => Index in the search query where start time is present
 *                  [out]*end_time_index => Index in the search query where start time is present
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void FindSearchParamsIndex(_in_ EITDB_PARAMBAG *search_param,_in_ ULONG num_of_params,
                                  _out_ ULONG *no_of_services,_out_ ULONG *no_of_events,
                                  _out_ ULONG *start_time_index,_out_ ULONG *end_time_index)
{
    ULONG search_param_index = 0;

    EITDB_FUNC_ENTRY();

    for(;search_param_index < num_of_params;search_param_index++,search_param++)
    {
        switch(search_param->prop_id)
        {
            case E_EVENT_PROP_SERVICE_ID:
            {
                (*no_of_services)++;
                break;
            }
            case E_EVENT_PROP_EVENT_ID:
            {
                (*no_of_events)++;
                break;
            }
            case E_EVENT_PROP_EVENT_START_TIME:
            {
                *start_time_index = search_param_index;
                break;
            }
            case E_EVENT_PROP_EVENT_END_TIME:
            {
                *end_time_index = search_param_index;
                break;
            }
            default:
                break;
        }
    }
    EITDB_FUNC_EXIT(OK);
}


/*******************************************************************************
 *  Function Name : ConvertUpnpDataFormatToEventRef
 *  Description   : Converts Upnp EventID format to DVB_EVENT_REF structure
 *
 *  Parameters    : [in]*data => The UPNP event id value
 *                  [out]*event_ref => Converted event reference
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void ConvertUpnpDataFormatToEventRef(_in_ UBYTE *data,_out_ DVB_EVENT_REF *event_ref)
{
    EITDB_FUNC_ENTRY();
    sscanf((char *)data,"%hu,%hu,%hu,%hu",&event_ref->original_network_id,
                                          &event_ref->transport_stream_id,
                                          &event_ref->service_id,
                                          &event_ref->event_id);
    EITDB_FUNC_EXIT(OK);
}

/*******************************************************************************
 *  Function Name : ConvertUpnpDataFormatToServRef
 *  Description   : Converts Upnp ChannelId format to SERVICE_REF structure
 *
 *  Parameters    : [in]*data => The UPNP event id value
 *                  [out]*serv_ref => Converted service reference
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void ConvertUpnpDataFormatToServRef(_in_ UBYTE *data,_out_ SERVICE_REF *serv_ref)
{
    EITDB_FUNC_ENTRY();
    sscanf((char *)data,"%hu,%hu,%hu",&serv_ref->original_network_id,
                                      &serv_ref->transport_stream_id,
                                      &serv_ref->service_id);
    EITDB_FUNC_EXIT(OK);
}

/*******************************************************************************
 *  Function Name : ValidateStartTimeOperator
 *  Description   : Validates the operator in the start time parameter. Following is the behaviour
 *                  *********Please Note**************
 *                  1. '=' is not allowed if the search query has start time and end time parameter
 *                  2. Operators '!=','<','<=' are not allowed for start time
 *
 *  Parameters    : [in]*start_time => The start time value to validate
 *                  [in]start_and_end_time_present => Both start time and end time present
 *                                                    in the search query
 *  Changes       :
 *  Returns       : OK if valid else NOT_OK
 ******************************************************************************/
static STATUS ValidateStartTimeOperator(_in_ EITDB_PARAMBAG *start_time,
                                        _in_ BOOLEAN start_and_end_time_present)
{
    STATUS status = OK;

    EITDB_FUNC_ENTRY();
    switch(start_time->operator)
    {
        case EITDB_PARAMETER_OPERATOR_EQUALS_TO:
            {
                /*This check is for the condition when start time and end time are present
                  in the search query, operator '=' is not supported for start time*/
                status = (start_and_end_time_present == TRUE)?NOT_OK:OK;
                break;
            }
        case EITDB_PARAMETER_OPERATOR_NOT_EQUAL_TO:
        case EITDB_PARAMETER_OPERATOR_LESS_THAN:
        case EITDB_PARAMETER_OPERATOR_LESS_THAN_OR_EQUALS_TO:
            {
                status = NOT_OK;
                break;
            }
        default:
            break;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ValidateEndTimeOperator
 *  Description   : Validates the operator in the end time parameter. Following is the behaviour
 *                  *********Please Note**************
 *                  1.Operators '=','!=','>','>=' are not allowed for end time
 *
 *  Parameters    : [in]*end_time => The end time value to validate
 *  Changes       :
 *  Returns       : OK if valid else NOT_OK
 ******************************************************************************/
static STATUS ValidateEndTimeOperator(_in_ EITDB_PARAMBAG *end_time)
{
    STATUS status = OK;
    EITDB_FUNC_ENTRY();
    switch(end_time->operator)
    {
        case EITDB_PARAMETER_OPERATOR_EQUALS_TO:
        case EITDB_PARAMETER_OPERATOR_NOT_EQUAL_TO:
        case EITDB_PARAMETER_OPERATOR_GREATER_THAN:
        case EITDB_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUALS_TO:
            {
                status = NOT_OK;
                break;
            }
        default:
            break;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : VerifyISO8601UTCTime
 *  Description   : Validates the time value in the start time/end time parameter. Following should
 *                  be the format. <Format: "YYYY-MM-DDThh:mm:ssZ">
 *
 *  Parameters    : [in]*iso_time => The time value to validate
 *  Changes       :
 *  Returns       : OK if valid else NOT_OK
 ******************************************************************************/
static STATUS VerifyISO8601UTCTime(_in_ UBYTE *iso_time)
{
    STATUS status = NOT_OK;
    EITDB_FUNC_ENTRY();
    if(strlen((char *)iso_time) == ISO8601_UTC_TIME_LENGTH)
    {
        if((iso_time[4] == '-') && (iso_time[7] == '-') && (iso_time[10] == 'T')
            &&(iso_time[13] == ':')&&(iso_time[16] == ':')&&(iso_time[19] == 'Z'))
        {
            status = OK;
        }
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ValidateServiceIdValue
 *  Description   : Validates the service id(upnp@channelId) value. Following
 *                  should be the format. Format: "NetworkID,TsId,ServId"
 *
 *  Parameters    : [in]*service_id_value => Service id value
 *  Changes       :
 *  Returns       : OK if valid else NOT_OK
 ******************************************************************************/
static STATUS ValidateServiceIdValue(_in_ UBYTE *service_id_value)
{
    STATUS status;
    USHORT param_one,param_two,param_three;
    UBYTE read_params;
    EITDB_FUNC_ENTRY();
    read_params = sscanf((char *)service_id_value,"%hu,%hu,%hu",&param_one,&param_two,&param_three);

    status = (read_params == SERVICE_REF_PARAMS)?OK:NOT_OK;

    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ValidateProgramIdValue
 *  Description   : Validates the program id(upnp@programId) value. Following
 *                  should be the format. Format: "NetworkID,TsId,ServId,EventId"
 *
 *  Parameters    : [in]*program_id_value => Program id value
 *  Changes       :
 *  Returns       : OK if valid else NOT_OK
 ******************************************************************************/
static STATUS ValidateProgramIdValue(_in_ UBYTE *program_id_value)
{
    STATUS status;
    USHORT param_one,param_two,param_three,param_four;
    UBYTE read_params;
    EITDB_FUNC_ENTRY();
    read_params = sscanf((char *)program_id_value,"%hu,%hu,%hu,%hu",&param_one,&param_two,&param_three,&param_four);

    status = (read_params == EVENT_REF_PARAMS)?OK:NOT_OK;
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : IsStartTimeLessThanEndTime
 *  Description   : Validates if start time is less than end time in the search query
 *
 *  Parameters    : [in]*start_time => Start time parameter
 *                  [in]*end_time => End time parameter
 *  Changes       :
 *  Returns       : OK if start time is less else NOT_OK
 ******************************************************************************/
static STATUS IsStartTimeLessThanEndTime(_in_ EITDB_PARAMBAG *start_time,_in_ EITDB_PARAMBAG *end_time)
{
    STATUS status = OK;
    EITDB_FUNC_ENTRY();
    if(strcmp((char *)start_time->data.string_data,(char *)end_time->data.string_data) >= 0)
    {
        status = NOT_OK;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ValidateStartTimeandEndTime
 *  Description   : Validate the start time and end time pair present in the search query
 *
 *  Parameters    : [in]*p_search_param => Search query in form of parambags
 *                  [in]search_idx => Start index in the search query
 *                  [in]max_search_idx => Max search index in the search query
 *  Changes       :
 *  Returns       : OK if start time is less else NOT_OK
 ******************************************************************************/
static STATUS ValidateStartTimeandEndTime(_in_ EITDB_PARAMBAG *p_search_param,_in_ ULONG search_idx,_in_ ULONG max_search_idx)
{
    STATUS status = OK;
    EITDB_PARAMBAG *search_param,*start_time = NULL,*end_time = NULL,*cond_operator = NULL;
    UBYTE num_of_params_left = (UBYTE)(max_search_idx - search_idx);
    NDS_TIME current_time;
    UBYTE iso_time_buffer[MAX_ISO_8601_TIME_BUFFER_LEN];
    EITDB_PARAMBAG current_time_parambag;

    EITDB_FUNC_ENTRY();
    search_param = p_search_param + search_idx;

    if((num_of_params_left == PARAMS_HAVING_START_AND_END_TIME_WITH_PARANTH)||
        (num_of_params_left == PARAMS_HAVING_START_AND_END_TIME))
    {
        /*Expecting search in format ((start_time <opeartor> <value>) and (start_time <opeartor> <value>))*/
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Expecting criteria to have start time and end time"));
        status = IsSearchableProperty(E_EVENT_PROP_EVENT_START_TIME);
        status |= IsSearchableProperty(E_EVENT_PROP_EVENT_END_TIME);

        /*Searching for a start time and end time in the given search query*/
        while(((start_time == NULL)||(end_time == NULL))&&(num_of_params_left != 0)&&(status == OK))
        {
            if(search_param->prop_id == E_EVENT_PROP_EVENT_START_TIME)
            {
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Found start time parameter"));
                status = NOT_OK;
                if(start_time == NULL)
                {
                    /*Found a start time search param*/
                    start_time = search_param;
                    /*Validating the start time parameter*/
                    status = ValidateStartTimeOperator(start_time,TRUE);
                    if(status == OK)
                    {
                        status = VerifyISO8601UTCTime(start_time->data.string_data);
                    }
                }
            }
            else if(search_param->prop_id == E_EVENT_PROP_EVENT_END_TIME)
            {
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Found end time parameter"));
                status = NOT_OK;
                if(end_time == NULL)
                {
                    /*Found an end time search param*/
                    end_time = search_param;
                    /*Validating the end time parameter*/
                    status = ValidateEndTimeOperator(end_time);
                    if(status == OK)
                    {
                        status = VerifyISO8601UTCTime(end_time->data.string_data);
                    }
                }
            }
            num_of_params_left--;
            search_param++;
        }

        if((status == OK)&&(start_time)&&(end_time))
        {
            status = NOT_OK;
            /*Now get the operator param at the middle of the pattern of param bag starting from search_idx
              The conditional operator between start time and end time should be only 'and'*/
            cond_operator = p_search_param + search_idx + (max_search_idx - search_idx)/2;

            if(cond_operator->operator == EITDB_PARAMETER_OPERATOR_AND)
            {
                status = IsStartTimeLessThanEndTime(start_time,end_time);
            }
            else
            {
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Conditional param b/n start and end time is not and"));
            }
        }
        else
        {
            status = NOT_OK;
        }
    }
    else if((num_of_params_left == PARAMS_HAVING_START_OR_END_TIME_WITH_PARANTH)||
            (num_of_params_left == PARAMS_HAVING_START_OR_END_TIME))
    {
        /*Expecting search format having only start time or end time*/
        while(((start_time == NULL)&&(end_time == NULL))&&(num_of_params_left != 0)&&(status == OK))
        {
            if(search_param->prop_id == E_EVENT_PROP_EVENT_START_TIME)
            {
                /*Found a start time search param*/
                status = IsSearchableProperty(E_EVENT_PROP_EVENT_START_TIME);
                if(status == OK)
                {
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Found start time parameter"));
                    start_time = search_param;
                    status = ValidateStartTimeOperator(start_time,FALSE);
                    if(status == OK)
                    {
                        status = VerifyISO8601UTCTime(start_time->data.string_data);
                    }
                 }
            }
            else if(search_param->prop_id == E_EVENT_PROP_EVENT_END_TIME)
            {
                /*Found an end time search param*/
                status = IsSearchableProperty(E_EVENT_PROP_EVENT_END_TIME);
                if(status == OK)
                {
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Found end time parameter only."
                                   "Search will be performed w.r.t. current time. Current Time should be less than the end time"));
                    end_time = search_param;
                    /*Check the operators valid on end time*/
                    status = ValidateEndTimeOperator(end_time);
                    if(status == OK)
                    {
                        status = VerifyISO8601UTCTime(end_time->data.string_data);
                        if(status == OK)
                        {
                            status = GetUtcNdsCurrentTime(&current_time);
                        }

                        if(status == OK)
                        {
                            ConvertNdsTimetoISO8601(&current_time,iso_time_buffer);
                            current_time_parambag.data.string_data = iso_time_buffer;
                            status = IsStartTimeLessThanEndTime(&current_time_parambag,end_time);
                            if(status != OK)
                            {
                                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Current Time greater than end time given"));
                                end_time = search_param;
                            }
                        }
                    }
                 }
            }
            num_of_params_left--;
            search_param++;
        }

        if((start_time == NULL)&&(end_time == NULL))
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Criteria not having start time and end time"));
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"And operator is not allowed"));
            /*Either start time or end time are not found so error in pattern*/
            status = NOT_OK;
        }
    }
    else
    {
        status = NOT_OK;
    }

    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : CompareEventAscStartTime
 *  Description   : This function is used for Quicksort for comparing the start time
 *                  of two events while sorting in ascending order
 *
 *  Parameters    : [in]first_event => First event to compare
 *                  [in]second_event => Second event to compare
 *  Changes       :
 *  Returns       : < 1 => If first event start time is less than second event start time
 *                  = 0 => If first event start time is equal to second event start time
 *                  > 1 => If first event start time is greater than second event start time
 ******************************************************************************/
static int CompareEventAscStartTime(_in_ const void *first_event,_in_ const void *second_event)
{
    EITDB_EVENT_SEARCH_LIST *event_one = (EITDB_EVENT_SEARCH_LIST *)first_event;
    EITDB_EVENT_SEARCH_LIST *event_two = (EITDB_EVENT_SEARCH_LIST *)second_event;

    if(event_one->event_start_time.mjd == event_two->event_start_time.mjd)
    {
        return (event_one->event_start_time.mutc - event_two->event_start_time.mutc);
    }
    else
    {
        return (event_one->event_start_time.mjd - event_two->event_start_time.mjd);
    }
}

/*******************************************************************************
 *  Function Name : CompareEventDescStartTime
 *  Description   : This function is used for Quicksort for comparing the start time
 *                  of two events while sorting in descending order
 *
 *  Parameters    : [in]first_event => First event to compare
 *                  [in]second_event => Second event to compare
 *  Changes       :
 *  Returns       : < 1 => If first event start time is less than second event start time
 *                  = 0 => If first event start time is equal to second event start time
 *                  > 1 => If first event start time is greater than second event start time
 ******************************************************************************/
static int CompareEventDescStartTime(_in_ const void *first_event,_in_ const void *second_event)
{
    EITDB_EVENT_SEARCH_LIST *event_one = (EITDB_EVENT_SEARCH_LIST *)first_event;
    EITDB_EVENT_SEARCH_LIST *event_two = (EITDB_EVENT_SEARCH_LIST *)second_event;

    if(event_two->event_start_time.mjd == event_one->event_start_time.mjd)
    {
        return (event_two->event_start_time.mutc - event_one->event_start_time.mutc);
    }
    else
    {
        return (event_two->event_start_time.mjd - event_one->event_start_time.mjd);
    }
}

/*******************************************************************************
 *  Function Name : EITDB_ValidateSearch
 *  Description   : Validates the search criteria provided
 *
 *  Parameters    : [in]session_handle => Currently unused
 *                  [in]*pSearch_param => Search criteria as parambags
 *                  [out]*isValid => Search critera valid or not
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EITDB_ValidateSearch(_in_ EITDB_SESSION_HANDLE session_handle, _in_ EITDB_SEARCH_PARAM *pSearch_param, _out_ BOOLEAN *isValid)
{
    STATUS status = OK;
    ULONG search_param_idx = 0;
    UBYTE search_params_present =0;
    UBYTE open_paranthesis_num = 0;
    EITDB_PARAMBAG *search_param = NULL;
    ULONG num_of_params = 0;

    EITDB_FUNC_ENTRY();
    if((pSearch_param == NULL)||(isValid == NULL))
    {
        status = NOT_OK;
    }
    else
    {
        *isValid = TRUE;
        search_param = pSearch_param->pParam_bag;
        num_of_params = pSearch_param->num_of_params;

        for(;(search_param_idx < num_of_params)&&(status == OK);search_param_idx++)
        {
            switch(search_param[search_param_idx].operator)
            {
                case EITDB_PARAMETER_OPEN_PARANTHESIS:
                {
                    open_paranthesis_num++;
                    break;
                }
                case EITDB_PARAMETER_CLOSE_PARANTHESIS:
                {
                    open_paranthesis_num--;
                    break;
                }
                case EITDB_PARAMETER_OPERATOR_AND:
                {
                    status = NOT_OK;
                    if(open_paranthesis_num == 0) /*Service ID and Event IDs are parsed. Now parse start time or endtime*/
                    {
                        /*Start and End time are not valid for event search*/
                        if((search_params_present & EVENT_ID_SEARCH_PRESENT) != EVENT_ID_SEARCH_PRESENT)
                        {
                            /*Validate the rest of the params supposed to contain start time and/or end time */
                            status = ValidateStartTimeandEndTime(search_param,search_param_idx + 1,num_of_params);
                            if(status == OK)
                            {
                                /*Provided search param is valid*/
                                search_param_idx = num_of_params; /*To indicate the end of search params*/
                            }
                            else
                            {
                                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Start time and end time passed is invalid"));
                            }
                        }
                    }
                    break;
                }
                case EITDB_PARAMETER_OPERATOR_OR:
                {
                    /*OR will be allowed for patterns like ((service_id OR service_id)), ((event_id OR event_id))
                        Search based on mix of service id and event id is not possible and is invalid*/
                    if(((search_params_present & CHANNEL_ID_SEARCH_PRESENT) == CHANNEL_ID_SEARCH_PRESENT)&&
                        ((search_params_present & EVENT_ID_SEARCH_PRESENT) == EVENT_ID_SEARCH_PRESENT))
                    {
                        /*Both service id and event id cannot be present according to the allowed patterns*/
                        status = NOT_OK;
                        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service Id and Event Id both present in the query"));
                    }
                    break;
                }
                case EITDB_PARAMETER_OPERATOR_EQUALS_TO:
                {
                    status = IsSearchableProperty(search_param[search_param_idx].prop_id);
                    if(status == OK)
                    {
                        switch(search_param[search_param_idx].prop_id)
                        {
                            case E_EVENT_PROP_SERVICE_ID:
                            {
                                status = ValidateServiceIdValue(search_param[search_param_idx].data.string_data);
                                if(status == OK)
                                {
                                    search_params_present |= CHANNEL_ID_SEARCH_PRESENT;
                                }
                                else
                                {
                                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid Service ID value"));
                                }
                                break;
                            }
                            case E_EVENT_PROP_EVENT_ID:
                            {
                                status = ValidateProgramIdValue(search_param[search_param_idx].data.string_data);
                                if(status == OK)
                                {
                                    search_params_present |= EVENT_ID_SEARCH_PRESENT;
                                }
                                else
                                {
                                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid event ID value"));
                                }
                                break;
                            }
                            case E_EVENT_PROP_EVENT_START_TIME:
                            case E_EVENT_PROP_EVENT_END_TIME:
                            {
                                status = ValidateStartTimeandEndTime(search_param,0,num_of_params);
                                if(status == OK)
                                {
                                    search_param_idx = num_of_params;
                                }
                                else
                                {
                                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid start time or end time value"));
                                }
                                break;
                            }
                            default:
                            {
                                /*Any other property are not supposed to come here according to the allowed patterns*/
                                status = NOT_OK;
                                break;
                            }
                        }
                    }
                    break;
                }
                /*This is for search based on start time and end time*/
                case EITDB_PARAMETER_OPERATOR_GREATER_THAN:
                case EITDB_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUALS_TO:
                case EITDB_PARAMETER_OPERATOR_LESS_THAN:
                case EITDB_PARAMETER_OPERATOR_LESS_THAN_OR_EQUALS_TO:
                {
                    switch(search_param[search_param_idx].prop_id)
                    {
                        case E_EVENT_PROP_EVENT_START_TIME:
                        case E_EVENT_PROP_EVENT_END_TIME:
                        {
                            status = ValidateStartTimeandEndTime(search_param,0,num_of_params);
                            if(status == OK)
                            {
                                search_param_idx = num_of_params;
                            }
                            break;
                        }
                        default:
                        {
                            /*Any other property is not supposed to come here according to the allowed patterns*/
                            status = NOT_OK;
                            break;
                        }
                    }
                    break;
                }
                default:
                {
                    status = NOT_OK;
                    break;
                }
            }
        }
    }

    if((status == NOT_OK)&&(isValid != NULL))
    {
        *isValid = FALSE;
    }

    EITDB_FUNC_EXIT(status);
}


/*******************************************************************************
 *  Function Name : EITDB_RegisterClient
 *  Description   : Registers a client to EITDB
 *
 *  Parameters    : [in]*pClient_cbs => Notification callbacks for client
 *                  [out]*pClient_handle => Client handle provided to client
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_RegisterClient( _in_ EITDB_CLIENT_CBS *pClient_cbs, _out_ EITDB_CLIENT_HANDLE *pClient_handle )
{
    STATUS status = NOT_OK;
    UBYTE client_idx;
    EITDB_FUNC_ENTRY();
    if(pClient_cbs && pClient_handle)
    {
        for(client_idx = 0;client_idx  < MAX_NUM_OF_CLIENT_SUPPORTED;client_idx++)
        {
            if(eitdb_client_list[client_idx].client_id == 0)
            {
                eitdb_client_list[client_idx].client_id = client_idx + 1;    /*Client ids will be from 1-255*/
                eitdb_client_list[client_idx].num_of_sessions_holding = 0;
                /*As of now client callbacks won't be used*/
                *pClient_handle = (EITDB_CLIENT_HANDLE)&eitdb_client_list[client_idx];
                status = OK;
                break;
            }
        }
    }
    EITDB_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : EITDB_UnRegisterClient
 *  Description   : Unregisters a client from EITDB
 *
 *  Parameters    : [in]client_handle => Client handle to unregister
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_UnRegisterClient( _in_ const EITDB_CLIENT_HANDLE client_handle)
{
    STATUS status = NOT_OK;
    EITDB_CLIENT *p_eitdb_client;
    EITDB_FUNC_ENTRY();
    if(client_handle)
    {
        p_eitdb_client = (EITDB_CLIENT *)client_handle;
        p_eitdb_client->client_id = 0;
        status = OK;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDB_CreateSession
 *  Description   : Creates a session with EITDB to use during fetching result.
 *                  This session has two memory tags which stores the service list
 *                  given and search query and the other one contains the searched
 *                  event id list. Both are freed once the search results are copied
 *                  to the actual list which is passed to UMS
 *
 *  Parameters    : [in]client_handle => Client handle
 *                  [out]*pSession_handle  => Session handle returned to client
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_CreateSession( _in_ const EITDB_CLIENT_HANDLE client_handle,  _out_ EITDB_SESSION_HANDLE *pSession_handle )
{
    STATUS status = NOT_OK;
    UBYTE session_idx;
    EITDB_CLIENT *p_eitdb_client;
    EITDB_FUNC_ENTRY();
    if((client_handle)&&(pSession_handle))
    {
        p_eitdb_client = (EITDB_CLIENT *)client_handle;
        if(p_eitdb_client->num_of_sessions_holding < MAX_SESSION_PER_CLIENT)
        {
            for(session_idx = 0; session_idx < MAX_NUM_OF_SESSION; session_idx++)
            {
                if(eitdb_session_list[session_idx].session_id == 0)
                {
                    eitdb_session_list[session_idx].session_id = session_idx + 1;
                    eitdb_session_list[session_idx].client_handle = client_handle;
                    p_eitdb_client->num_of_sessions_holding++;
                    *pSession_handle = (EITDB_SESSION_HANDLE)(eitdb_session_list + session_idx);
                    status = OK;
                    break;
                }
            }
        }
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDB_ReleaseSession
 *  Description   : Releases a session with EITDB
 *
 *  Parameters    :[in]session_handle  => Session handle to release
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_ReleaseSession ( _in_ EITDB_SESSION_HANDLE session_handle)
{
    STATUS status = NOT_OK;
    EITDB_SESSION_DATA *eitdb_session;
    EITDB_CLIENT *eitdb_client;
    EITDB_FUNC_ENTRY();
    if(session_handle)
    {
        eitdb_session = (EITDB_SESSION_DATA *)session_handle;
        eitdb_client = (EITDB_CLIENT *)eitdb_session->client_handle;
        eitdb_client->num_of_sessions_holding--;
        eitdb_session->session_id = 0;
        status = OK;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : SearchEventsFromEventBasedQuery
 *  Description   : Searches for events for a query only consisting of event references
 *
 *  Parameters    : [in_out]*eitdb_session  => EITDB session structure
 *                  [in]*search_param => Search query
 *                  [in]*sort_criteria => Sort criteria
 *                  [in]no_of_events => No of event refs prsent in search query
 *                  [out]*total_num_results => Total number of event references found valid
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
static STATUS SearchEventsFromEventBasedQuery(_in_out_ EITDB_SESSION_DATA *eitdb_session,_in_ EITDB_PARAMBAG *search_param,
                                              _in_ EITDB_SORT_CRITERIA_LIST *sort_criteria,_in_ ULONG no_of_events,
                                              _out_ ULONG *total_num_results)
{
    STATUS status = OK;
    EITDB_EVENT_SEARCH_LIST *search_event_list;
    MEMORY_TAG event_id_list_tag;
    ULONG event_idx = 0;
    CompareFunction cmp_func;

    EITDB_FUNC_ENTRY();

    status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&event_id_list_tag,
                                         NO_DISCARD,sizeof(EITDB_EVENT_SEARCH_LIST) * no_of_events);
    if(status == OK)
    {
        status = CMIMemoryLockInPartition(f_epgcont_partition_tag,event_id_list_tag,(void **)&search_event_list);
        if(status == OK)
        {
            /*Storing the event ref list tag in the eitdb session*/
            eitdb_session->event_list_tag = event_id_list_tag;

            memset(search_event_list,0,sizeof(EITDB_EVENT_SEARCH_LIST) * no_of_events);

            /*Converting all the event ids to the DVB_EVENT_REF values*/
            for(;event_idx < no_of_events;search_param++)
            {
                if(search_param->prop_id == E_EVENT_PROP_EVENT_ID)
                {
                    ConvertUpnpDataFormatToEventRef(search_param->data.string_data,&search_event_list[event_idx].event_ref);
                    event_idx++;
                }
            }

            /*Find all the events in the EIT storage*/
            FindEITDBInBandEventInEventList(search_event_list,no_of_events,total_num_results);

            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search events found: %lu",*total_num_results));

            if(*total_num_results == 1)
            {
                /*Only one event found. No need to sort. Just remove all the non-found events*/
                if(search_event_list[0].event_found != TRUE)
                {
                    for(event_idx = 1;event_idx < no_of_events;event_idx++)
                    {
                        if(search_event_list[event_idx].event_found == TRUE)
                        {
                            /*Moving the single event found to the starting of the event list*/
                            search_event_list[0] = search_event_list[event_idx];
                            break;
                        }
                    }
                }
            }
            else if(*total_num_results > 1)
            {
                /*Event found is more than one,so sort is possible.Now sort the list according to the sort order*/
                cmp_func = CompareEventAscStartTime;
                if(sort_criteria != NULL)
                {
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Start time sort order: %d",sort_criteria->criteria[0].order_type));
                    /*Sorting is supported only on Start Time*/
                    if(sort_criteria->criteria[0].order_type == EITDB_SORT_ORDER_DESCENDING)
                    {
                        cmp_func = CompareEventDescStartTime;
                    }
                }
                /*Sorting the events based on start time*/
                qsort(search_event_list,no_of_events,sizeof(EITDB_EVENT_SEARCH_LIST),cmp_func);
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Sorting based on given sort criteria finished"));
            }

            CMIMemoryUnlockInPartition(f_epgcont_partition_tag,event_id_list_tag);

            if(*total_num_results == 0)
            {
                CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&event_id_list_tag);
                eitdb_session->event_list_tag = NULL;
            }
        }
        else
        {
            CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&event_id_list_tag);
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to lock memory for event list"));
        }
    }
    else
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to allocate memory for event list"));
    }

    EITDB_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : ConvertServParamsToEITDBRespFormat
 *  Description   : Searches for service references in the search query and puts them into 'eitdb_resp'
 *                  structure. 'eitdb_resp' structure is the final query response structure
 *
 *  Parameters    :[in_out]*eitdb_session  => EITDB session structure
 *                 [in]*search_param => Search query
 *                 [in]default_filter => Is it Filter for default search query or not
 *                 [out]*eitdb_resp => EITDB response structure
 *                 [in]no_of_services => Total number of service references present in search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
static STATUS ConvertServParamsToEITDBRespFormat(_in_out_ EITDB_SESSION_DATA *eitdb_session,_in_ EITDB_PARAMBAG *search_param,
                                                 _in_ BOOLEAN default_filter,_out_ EITDB_WINDOW_RESP *eitdb_resp,
                                                 _in_ ULONG no_of_services)
{
    STATUS status;
    MEMORY_TAG service_ref_list_tag;
    ULONG service_index = 0;
    ULONG search_param_index = 0;

    EITDB_FUNC_ENTRY();

    eitdb_resp->num_services = no_of_services;
    status = CMIMemoryRequestInPartition(f_epgcont_partition_tag, &service_ref_list_tag,
                                         NO_DISCARD,sizeof(EITDB_SERVICE_INFO) * no_of_services);
    if(status == OK)
    {
        status = CMIMemoryLockInPartition(f_epgcont_partition_tag,service_ref_list_tag,(void **)&eitdb_resp->eitdb_resp_serv);
        if(status == OK)
        {
            /*Storing the service ref list tag in the eitdb session*/
            eitdb_session->service_list_tag = service_ref_list_tag;

            for(;service_index < no_of_services;search_param_index++)
            {
                if(search_param[search_param_index].prop_id == E_EVENT_PROP_SERVICE_ID)
                {
                    if(default_filter == FALSE)
                    {
                        ConvertUpnpDataFormatToServRef(search_param[search_param_index].data.string_data,
                                                       &eitdb_resp->eitdb_resp_serv[service_index].serv_ref);
                    }
                    else
                    {
                        memcpy(&eitdb_resp->eitdb_resp_serv[service_index].serv_ref,
                               search_param[search_param_index].data.aggr_data.pData,
                               sizeof(SERVICE_REF));
                    }

                    eitdb_resp->eitdb_resp_serv[service_index].no_of_events = 0;

                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Found one service. Serv Ref:<%u,%u,%u>",
                                                eitdb_resp->eitdb_resp_serv[service_index].serv_ref.original_network_id,
                                                eitdb_resp->eitdb_resp_serv[service_index].serv_ref.transport_stream_id,
                                                eitdb_resp->eitdb_resp_serv[service_index].serv_ref.service_id));
                    service_index++;
                }
            }
        }
        else
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to lock memory storing service refs from search query"));
            CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&service_ref_list_tag);
        }
    }
    else
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to allocate memory for storing service refs from search query"));
    }

    EITDB_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : ConvertTimeParamsToEITDBReqFormat
 *  Description   : Searches for start time/end time params in the search query
 *                  and puts them into 'eitdb_req' structure. 'eitdb_req' structure
 *                  is used for storing the start time and end time for search
 *
 *  Parameters    : [in]*search_param => Search query
 *                  [in]start_time_index => Index of start time parameter in the search query
 *                  [in]end_time_index => Index of end time parameter in the search query
 *                  [out]*eitdb_req => The request structure
 *                  [out]*event_pf => To denote whether to consider the current event or not for search
 *                  [out]*fetch_all_events => To denote whether to fetch all the events
 *                  [out]*include_end_time => To denote whether to include event ending at search
 *                                            query end time for search
 *                  [out]*default_filter ==> To denote whether to go for default search
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void ConvertTimeParamsToEITDBReqFormat(_in_ EITDB_PARAMBAG *search_param,_in_ ULONG start_time_index,
                                              _in_ ULONG end_time_index,_out_ EITDB_WINDOW_REQ *eitdb_req,
                                              _out_ EITDB_PRESENT_FOLLOWING *event_pf,_out_ BOOLEAN *fetch_all_events,
                                              _out_ BOOLEAN *include_end_time,_out_ BOOLEAN *default_filter)
{
    NDS_TIME end_date_time;
    LONG window_duration;

    EITDB_FUNC_ENTRY();

    if(search_param[start_time_index].prop_id == E_EVENT_PROP_EVENT_START_TIME)
    {
        ConvertISO8601toNdsTime(search_param[start_time_index].data.string_data,&eitdb_req->start_date_time);
        if(search_param[start_time_index].operator == EITDB_PARAMETER_OPERATOR_GREATER_THAN)
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search will happen from following event"));
            *event_pf = EITDB_FOLLOWING_EVENT;
        }
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Start time parse successful in search query. Start time MJD: %hu, UTC: %lu",
                                                                            eitdb_req->start_date_time.mjd,eitdb_req->start_date_time.mutc));
    }
    else
    {
        GetUtcNdsCurrentTime(&eitdb_req->start_date_time);
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Start time not found in the search query. So taking current time for search"));
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Start time MJD: %hu, UTC: %lu",
                                                                  eitdb_req->start_date_time.mjd,eitdb_req->start_date_time.mutc));
    }

    if(search_param[end_time_index].prop_id == E_EVENT_PROP_EVENT_END_TIME)
    {
        ConvertISO8601toNdsTime(search_param[end_time_index].data.string_data,&end_date_time);
        CalculateNDSTimeDiff(&end_date_time,&eitdb_req->start_date_time,&window_duration);
        eitdb_req->window_duration = (window_duration > 0)?(ULONG)window_duration:0u;
        if(search_param[end_time_index].operator == EITDB_PARAMETER_OPERATOR_LESS_THAN)
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search will not include event ending at end time specified"));
            *include_end_time = FALSE;
        }
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"End time parse successful in search query. End Time MJD: %d, mutc: %d",
                                                                  end_date_time.mjd,end_date_time.mutc));
    }
    else
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"End time not present in search query. So taking duration as 0"));
        eitdb_req->window_duration = 0; /*Search based only on current event*/
        /*End time not present in the search query*/
        /*If the start time operator is '>' or '>=' then all the events for a service from the specified start time should be returned*/
        if(search_param[start_time_index].prop_id == E_EVENT_PROP_EVENT_START_TIME) /*This indicates that there is a valid search param*/
        {
            if((search_param[start_time_index].operator == EITDB_PARAMETER_OPERATOR_GREATER_THAN) ||
                (search_param[start_time_index].operator == EITDB_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUALS_TO))
            {
                *fetch_all_events = TRUE;
            }
        }
        else
        {
            /*This indicates both start and end time are not present in the search query.
              So to perform a browse on the services provided, which will return all the events of the service*/
            *default_filter = TRUE;
        }
    }
    EITDB_FUNC_EXIT(OK);
}


/*******************************************************************************
 *  Function Name : FetchServParamsToEITDBRespFormat
 *  Description   : Fetches the service reference from the EITDB service list and puts them into 'eitdb_resp'
 *                  structure. 'eitdb_resp' structure is the final query response structure. This is used
 *                  for the search query having only start time or/and end time
 *
 *  Parameters    : [in]*eitdb_session  => EITDB session structure
 *                  [out]*eitdb_resp => EITDB response structure
 *                  [in]no_of_services => Total number of service references present in search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
static STATUS FetchServParamsToEITDBRespFormat(EITDB_SESSION_DATA *eitdb_session,EITDB_WINDOW_RESP *eitdb_resp,
                                                                      EITDB_NUM_OF_SERVICES *num_serv_breakup)
{
    STATUS status;
    MEMORY_TAG service_ref_list_tag;
    SERVICE_REF *serv_ref;
    ULONG service_index = 0;
    ULONG no_of_services;

    EITDB_FUNC_ENTRY();

    no_of_services = num_serv_breakup->num_si_services + num_serv_breakup->num_non_si_services;
    eitdb_resp->num_services = no_of_services;
    status = CMIMemoryRequestInPartition(f_epgcont_partition_tag, &service_ref_list_tag,NO_DISCARD,sizeof(EITDB_SERVICE_INFO)*no_of_services);
    if(status == OK)
    {
        status = CMIMemoryLockInPartition(f_epgcont_partition_tag,service_ref_list_tag,(void **)&eitdb_resp->eitdb_resp_serv);
        if(status == OK)
        {
            /*Update the service list tag in session structure. This will be required EITDB_GetResultEvents*/
            eitdb_session->service_list_tag = service_ref_list_tag;
            memset(eitdb_resp->eitdb_resp_serv,0x0,sizeof(EITDB_SERVICE_INFO) * no_of_services);
            for(;service_index < no_of_services;service_index++)
            {
                serv_ref = GetEITDBServiceRef(service_index,num_serv_breakup);
                if(serv_ref)
                {
                    memcpy(&eitdb_resp->eitdb_resp_serv[service_index].serv_ref,serv_ref,sizeof(SERVICE_REF));

                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Found one service. Serv Ref:<%d,%d,%d>",
                                                eitdb_resp->eitdb_resp_serv[service_index].serv_ref.original_network_id,
                                                eitdb_resp->eitdb_resp_serv[service_index].serv_ref.transport_stream_id,
                                                eitdb_resp->eitdb_resp_serv[service_index].serv_ref.service_id));
                }
                eitdb_resp->eitdb_resp_serv[service_index].no_of_events = 0;
            }
        }
        else
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to lock memory storing service refs in search query"));
            CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&service_ref_list_tag);
        }
    }
    else
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Unable to allocate memory for storing service refs in search query"));
    }

    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDB_StartSearch
 *  Description   : Performs a search based on the search and sort criteria
 *
 *  Parameters    : [in]session_handle => Session handle
 *                  [in]default_filter => The filter is default filter or not, TRUE in case of browse
 *                  [in]*p_search_param => Search Query
 *                  [in]*sort_criteria => Sort Criteria
 *                  [in]user_data => Private data passed to UMS
 *                  [in]start_index => Index to start from in the results list while returning search results
 *                  [in]required_num_results => Required number of search results
 *                  [out]* total_num_results => Total number of results found for the search query
 *                  [in]sync => Search in sync mode or async. Currently async mode is not supported
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_StartSearch(_in_ const EITDB_SESSION_HANDLE session_handle,_in_ BOOLEAN default_filter,
                         _in_ EITDB_SEARCH_PARAM *p_search_param,_in_ EITDB_SORT_CRITERIA_LIST *sort_criteria,
                         _in_ EITDB_CLIENT_USER_DATA user_data,_in_ ULONG start_index,
                         _in_ ULONG required_num_results,_out_ ULONG* total_num_results,_in_ BOOLEAN sync)
{
    STATUS status = NOT_OK;
    EITDB_PARAMBAG *search_param;
    EITDB_SESSION_DATA *eitdb_session;
    ULONG start_time_index = 0;
    ULONG end_time_index = 0;
    ULONG no_of_services = 0;
    ULONG no_of_events = 0;
    EITDB_WINDOW_REQ eitdb_req;
    EITDB_WINDOW_RESP eitdb_resp;
#ifdef ENABLE_EMD_SUPPORT
    sqlite_int64 *event_id_list;
#else
    USHORT *event_id_list;
#endif
    BOOLEAN start_time_sort_asc = TRUE;
    EITDB_PRESENT_FOLLOWING event_pf = EITDB_PRESENT_EVENT;
    BOOLEAN fetch_all_events = FALSE;
    BOOLEAN include_end_time = TRUE;
    EITDB_NUM_OF_SERVICES num_serv_breakup = {0};

    EITDB_FUNC_ENTRY();
    /*Validate the input params*/
    if((sync == TRUE)&&(session_handle != 0))
    {
        eitdb_session = (EITDB_SESSION_DATA *)session_handle;
        eitdb_session->service_list_tag = NULL;
        eitdb_session->event_list_tag = NULL;
        search_param = p_search_param->pParam_bag;

        /*Find number of services/events and the param index of start time and end time from the search query*/
        FindSearchParamsIndex(search_param,p_search_param->num_of_params,&no_of_services,&no_of_events,
                                                                        &start_time_index,&end_time_index);

        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search Query details: Services=> %d, Events=> %d, Start Time index=>%d, End Time Index=>%d",
                                                                                                                            no_of_services,no_of_events,start_time_index,end_time_index));

        /*According to the supported patterns if events are present in the search query, then it is an event based search of following pattern
            (Event ID)or(Event ID)or........(Event ID)
            This will search the events in the underlying databse and return the results accordingly. Start time and end time params are unexpected here*/
        if(no_of_events > 0)
        {
            /*This search is based on query containing only event refs*/
            status = SearchEventsFromEventBasedQuery(eitdb_session,search_param,sort_criteria,no_of_events,total_num_results);
        }
        else
        {
            /*This search is based on query containing service refs and start/time as optional params*/
            if(no_of_services > 0)
            {
                status = ConvertServParamsToEITDBRespFormat(eitdb_session,search_param,default_filter,&eitdb_resp,no_of_services);

                if((status == OK)&&(default_filter == FALSE))
                {
                    ConvertTimeParamsToEITDBReqFormat(search_param,start_time_index,end_time_index,&eitdb_req,&event_pf,
                                                      &fetch_all_events,&include_end_time,&default_filter);
                }
            }
            else
            {
                /*Service list is not entered in the search query. So adding service referenes to the search query from the stored service list*/
                no_of_services = GetNumberOfEITDBServicesAdded(&num_serv_breakup);
                if(no_of_services > 0)
                {
                    status = FetchServParamsToEITDBRespFormat(eitdb_session,&eitdb_resp,&num_serv_breakup);
                    if(status == OK)
                    {
                        ConvertTimeParamsToEITDBReqFormat(search_param,start_time_index,end_time_index,&eitdb_req,&event_pf,
                                                          &fetch_all_events,&include_end_time,&default_filter);
                    }
                }
                else
                {
                    status = NOT_OK;
                }
            }

            if(status == OK)
            {
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Params parsed. Starting the search now"));
                eitdb_req.start_index = start_index;
                eitdb_req.required_num_results = required_num_results;
                status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&eitdb_session->event_list_tag,
                                                     NO_DISCARD,SIZE_OF_RESULT_ITEM * required_num_results);
                if(status == OK)
                {
                    status = CMIMemoryLockInPartition(f_epgcont_partition_tag,eitdb_session->event_list_tag,(void **)&event_id_list);
                    if(status == OK)
                    {
                        /*Sorting based only on start time of events is only supported*/
                        if(sort_criteria != NULL)
                        {
                            if(sort_criteria->criteria[0].order_type == EITDB_SORT_ORDER_DESCENDING)
                            {
                                /*Indicating the the sort will be descending based on start time*/
                                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Sort should be in descending order of start time"));
                                start_time_sort_asc = FALSE;
                            }
                        }
                        else
                        {
                            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Sort criteria is NULL.So assuming default sort"));
                        }

                        if(default_filter == TRUE)
                        {
                            /*To be executed for whenever all the events of specific services are required. e.g In case of browse*/
                            GetEITDBInBandAllEvents(&eitdb_req,&eitdb_resp,total_num_results,start_time_sort_asc,event_id_list);
                        }
                        else
                        {
                            /*To be executed for whenever all the events between a time window of specific services are required.
                                e.g In case of search*/
                            GetEITDBInBandEvents(&eitdb_req,&eitdb_resp,(UBYTE)event_pf,fetch_all_events,include_end_time,
                                                 total_num_results,start_time_sort_asc,event_id_list);
                        }

                        CMIMemoryUnlockInPartition(f_epgcont_partition_tag,eitdb_session->event_list_tag);
                        CMIMemoryUnlockInPartition(f_epgcont_partition_tag,eitdb_session->service_list_tag);
                        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Search successful"));
                    }
                    else
                    {
                        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Couldn't lock event list tag.Search Failed!!!!!!"));
                        CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&eitdb_session->event_list_tag);
                        CMIMemoryUnlockInPartition(f_epgcont_partition_tag,eitdb_session->service_list_tag);
                        CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&eitdb_session->service_list_tag);
                    }
                }
                else
                {
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Couldn't acquire list tag memory. Search Failed!!!!!!"));
                    CMIMemoryUnlockInPartition(f_epgcont_partition_tag,eitdb_session->service_list_tag);
                    CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&eitdb_session->service_list_tag);
                }
            }
        }
    }
    EITDB_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : EITDB_GetResultEvents
 *  Description   : Copies the search results to the final list which is passed to UMS.
 *                  This is called after EITDB_StartSearch
 *
 *  Parameters    : [in]session_handle => Session handle
 *                  [in]retrieval_index => The index into the result list from where to copy the results
 *                  [in_out]*pNum_elems=> The number of events present in the result list
 *                  [out]*event_info => The event ref/row_id list to where the result needs to copied
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_GetResultEvents( _in_ const EITDB_SESSION_HANDLE session_handle,_in_ ULONG retrieval_index,
                              _in_out_ ULONG* pNum_elems,_in_out_ void* event_info)
{
    STATUS status = NOT_OK;
    EITDB_SERVICE_INFO *service_info_list;
    EITDB_EVENT_SEARCH_LIST *event_info_list;
    EITDB_SESSION_DATA *eitdb_session;
    MEMORY_TAG search_list_tag;
    MEMORY_TAG event_list_tag;
    UBYTE no_of_events = 0;
    ULONG event_index;
#ifdef ENABLE_EMD_SUPPORT
    sqlite_int64* row_id_list = (sqlite_int64 *)event_info;
    sqlite_int64 *event_id_list;
#else
    DVB_EVENT_REF* pEvent_ref = (DVB_EVENT_REF *)event_info;
    USHORT *event_id_list;
#endif

    EITDB_FUNC_ENTRY();
    if((pNum_elems != NULL) &&(event_info != NULL))
    {
        eitdb_session = (EITDB_SESSION_DATA *)session_handle;
        search_list_tag = eitdb_session->service_list_tag;

        /*This indicates that the search query was service based*/
        if(search_list_tag != NULL)
        {
            status = CMIMemoryLockInPartition(f_epgcont_partition_tag,search_list_tag,(void **)&service_info_list);

            if(status == OK)
            {
                /*This list containes list of event ids found during the search*/
                event_list_tag = eitdb_session->event_list_tag;
                status = CMIMemoryLockInPartition(f_epgcont_partition_tag,event_list_tag,(void **)&event_id_list);

                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Serv Ref: <%hu,%hu,%hu> , Num of events: %lu",
                                                                         service_info_list->serv_ref.original_network_id,
                                                                         service_info_list->serv_ref.transport_stream_id,
                                                                         service_info_list->serv_ref.service_id,
                                                                         service_info_list->no_of_events));

                /*No of events matched in the first service*/
                no_of_events = service_info_list->no_of_events;
                for(event_index = 0; event_index < *pNum_elems;)
                {
                    if(no_of_events == 0)
                    {
                        service_info_list++;
                        /*No of events matched in the next service*/
                        no_of_events = service_info_list->no_of_events;

                        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Serv Ref: <%hu,%hu,%hu> , Num of events: %lu",
                                                                                  service_info_list->serv_ref.original_network_id,
                                                                                  service_info_list->serv_ref.transport_stream_id,
                                                                                  service_info_list->serv_ref.service_id,
                                                                                  service_info_list->no_of_events));
                    }
                    else
                    {
                        /*Copy the events to the final list*/
#ifdef ENABLE_EMD_SUPPORT
                        *row_id_list = *event_id_list;
                        row_id_list++;
#else
                        pEvent_ref->original_network_id = service_info_list->serv_ref.original_network_id;
                        pEvent_ref->service_id = service_info_list->serv_ref.service_id;
                        pEvent_ref->transport_stream_id = service_info_list->serv_ref.transport_stream_id;
                        pEvent_ref->event_id = *event_id_list;
                        pEvent_ref++;
#endif
                        event_id_list++;
                        no_of_events--;
                        event_index++;
                    }
                }
                CMIMemoryUnlockInPartition(f_epgcont_partition_tag,search_list_tag);
                CMIMemoryUnlockInPartition(f_epgcont_partition_tag,event_list_tag);
            }
        }
        else
        {
            /*This indicates that the search query was event based*/
            event_list_tag = eitdb_session->event_list_tag;
            if(event_list_tag != NULL)
            {
                status = CMIMemoryLockInPartition(f_epgcont_partition_tag,event_list_tag,(void **)&event_info_list);
                if(status == OK)
                {
                    for(event_index = 0;event_index < (retrieval_index + *pNum_elems);event_info_list++)
                    {
                        if(event_info_list->event_found == TRUE)
                        {
                            if(retrieval_index <= event_index)
                            {
#ifdef ENABLE_EMD_SUPPORT
                                *row_id_list = event_info_list->row_id;
                                row_id_list ++;
#else
                                memcpy(pEvent_ref,&event_info_list->event_ref,sizeof(DVB_EVENT_REF));
                                pEvent_ref++;
#endif
                            }
                            event_index++;
                        }
                    }
                    CMIMemoryUnlockInPartition(f_epgcont_partition_tag,event_list_tag);
                }
            }
        }
    }

    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDB_StartRetriveResultForEvent
 *  Description   : Fetches the properties of the given event and stores in the
 *                  global structure 'current_eitdb_event_info'
 *
 *  Parameters    : [in]session_handle => Session handle
 *                  [in]*event_id => The event ref or row_id for which the properties need to be fetched
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_StartRetriveResultForEvent (_in_ const EITDB_SESSION_HANDLE session_handle,_in_ void *event_id)
{
    STATUS status = OK;
    EITDB_FUNC_ENTRY();

    status = GetEITDBEventInfoByEventId(event_id,&current_eitdb_event_info);

    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDB_GetPropData
 *  Description   : Called to fetch property values from the global structure 'current_eitdb_event_info'
 *                  whose data type is a data sturcture
 *
 *  Parameters    : [in]session_handle => Session handle
 *                  [in]instance => The instance of the property
 *                  [in]event_id => The event for which the property value needs to be fetched
 *                  [in]prop_id => The property for which value needs to be fetched
 *                  [out]*pData => The structure where the value will be passed
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_GetPropData (_in_ const EITDB_SESSION_HANDLE session_handle,_in_ ULONG instance,
                          _in_ void *event_id,_in_ EITDB_EVENT_PROPERTY prop_id,
                          _out_ EITDB_COMMON_DATA *pData)
{
    STATUS status = OK;

    EITDB_FUNC_ENTRY();
    /*To check whether the event for which the results are fetched and the event passed here match or not*/
    if (IS_SAME_EVENT(event_id))
    {
        if(prop_id < E_EVENT_PROP_MAX_PROP)
        {
           switch(prop_id)
           {
               case E_EVENT_PROP_EVENT_START_TIME:
               {
                   pData->data.time = &current_eitdb_event_info.event_start_time;
                   break;
               }
               case E_EVENT_PROP_EVENT_END_TIME:
               {
                   pData->data.time = &current_eitdb_event_info.event_end_time;
                   break;
               }
               case E_EVENT_PROP_EVENT_ID:
               case E_EVENT_PROP_SERVICE_ID:
               {
                   pData->data.event_ref = &current_eitdb_event_info.event_ref;
                   break;
               }
               default:
               {
                   status = NOT_OK;
                   break;
               }
           }
        }
    }
    else
    {
        status = NOT_OK;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : EITDB_GetPropShort
 *  Description   : Called to fetch property values from the global structure 'current_eitdb_event_info'
 *                  whose data type is short
 *
 *  Parameters    : [in]session_handle => Session handle
 *                  [in]instance => The instance of the property
 *                  [in]event_id => The event for which the property value needs to be fetched
 *                  [in]prop_id => The property for which value needs to be fetched
 *                  [out]*pVal => The structure where the value will be passed
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_GetPropShort (_in_ const EITDB_SESSION_HANDLE session_handle,_in_ ULONG instance,
                           _in_ void *event_id,_in_ EITDB_EVENT_PROPERTY prop_id,
                           _out_ USHORT *pVal )
{
    STATUS status = NOT_OK;

    EITDB_FUNC_ENTRY();
    /*To check whether the event for which the results are fetched and the event passed here match or not*/
    if (IS_SAME_EVENT(event_id))
    {
        if(pVal != NULL)
        {
            switch(prop_id)
            {
                case E_EVENT_PROP_SERVICE_NUMBER:
                case E_EVENT_PROP_SERVICE_ID:
                {
                    /*To put the proper service number here*/
                    *pVal = current_eitdb_event_info.logical_ch_num;
                    status = OK;
                    break;
                }
                case E_EVENT_PROP_SERIES_ID:
                {
                    *pVal = current_eitdb_event_info.series_id;
                    status = OK;
                    break;
                }
                default:
                    break;
            }
        }
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDB_GetPropByte
 *  Description   : Called to fetch property values from the global structure 'current_eitdb_event_info'
 *                  whose data type is byte
 *
 *  Parameters    : [in]session_handle => Session handle
 *                  [in]instance => The instance of the property
 *                  [in]event_id => The event for which the property value needs to be fetched
 *                  [in]prop_id => The property for which value needs to be fetched
 *                  [out]*pVal => The structure where the value will be passed
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_GetPropByte(_in_ const EITDB_SESSION_HANDLE session_handle,_in_ ULONG instance,
                         _in_ void *event_id,_in_ EITDB_EVENT_PROPERTY prop_id,
                         _out_ UBYTE *pVal)
{
    STATUS status = OK;

    EITDB_FUNC_ENTRY();
    /*To check whether the event for which the results are fetched and the event passed here match or not*/
    if(IS_SAME_EVENT(event_id))
    {
        switch(prop_id)
        {
            case E_EVENT_PROP_EVENT_RATING:
            {
                *pVal = current_eitdb_event_info.event_rating;
                break;
            }
            case E_EVENT_PROP_EVENT_GENRE:
            {
                *pVal = current_eitdb_event_info.event_genre;
                break;
            }
            case E_EVENT_PROP_EVENT_SUB_GENRE:
            {
                *pVal = current_eitdb_event_info.event_sub_genre;
                break;
            }
            default:
            {
                status = NOT_OK;
                break;
            }
        }
    }
    else
    {
        status = NOT_OK;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDB_GetPropString
 *  Description   : Called to fetch property values from the global structure 'current_eitdb_event_info'
 *                  whose data type is string
 *
 *  Parameters    : [in]session_handle => Session handle
 *                  [in]instance => The instance of the property
 *                  [in]event_id => The event for which the property value needs to be fetched
 *                  [in]prop_id => The property for which value needs to be fetched
 *                  [in]buff_length => The length of the buffer passed to store the data
 *                  [out]*pStr => The buffer where the data is returned
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_GetPropString(_in_ const EITDB_SESSION_HANDLE session_handle,_in_ ULONG instance,
                                  _in_ void *event_id,_in_ EITDB_EVENT_PROPERTY prop_id,
                                  _in_ ULONG buff_length,_out_ UBYTE *pStr)
{
    STATUS status = OK;
    USHORT src_length= 0;
    UBYTE  *eitdb_string =NULL;
    MEMORY_TAG memory_tag = NULL;

    EITDB_FUNC_ENTRY();

    memset(pStr,0,buff_length);

    /*To check whether the event for which the results are fetched and the event passed here match or not*/
    if(IS_SAME_EVENT(event_id))
    {
        switch(prop_id)
        {
            case E_EVENT_PROP_EVENT_NAME:
            {
                DvbStringLength((UBYTE*)current_eitdb_event_info.event_name, &src_length);
                status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&memory_tag,
                                                     NO_DISCARD,src_length + 1);
                if(status == OK)
                {
                    status = CMIMemoryLockInPartition(f_epgcont_partition_tag,memory_tag,(void **)&eitdb_string);
                    memcpy((char*)eitdb_string,(char *)current_eitdb_event_info.event_name,src_length );
                }
                break;
            }
            case E_EVENT_PROP_SERVICE_NAME:
            {
                DvbStringLength((UBYTE *)current_eitdb_event_info.service_name, &src_length);
                status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&memory_tag,
                                                     NO_DISCARD,src_length + 1);
                if(status == OK)
                {
                    status = CMIMemoryLockInPartition(f_epgcont_partition_tag,memory_tag,(void **)&eitdb_string);
                    memcpy((char*)eitdb_string,(char *)current_eitdb_event_info.service_name,src_length );
                }
                break;
            }
            case E_EVENT_PROP_EVENT_DESC:
            {
                DvbStringLength((UBYTE *)current_eitdb_event_info.synopsis, &src_length);

                status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&memory_tag,
                                                     NO_DISCARD,src_length + 1);
                if(status == OK)
                {
                    status = CMIMemoryLockInPartition(f_epgcont_partition_tag,memory_tag,(void **)&eitdb_string);
                    memcpy((char*)eitdb_string,(char *)current_eitdb_event_info.synopsis,src_length );
                }

                break;
            }
            case E_EVENT_PROP_EVENT_LONG_DESC:
            {
                DvbStringLength((UBYTE *)current_eitdb_event_info.extended_synopsis, &src_length);

                status = CMIMemoryRequestInPartition(f_epgcont_partition_tag,&memory_tag,
                                                     NO_DISCARD,src_length + 1);
                if(status == OK)
                {
                    status = CMIMemoryLockInPartition(f_epgcont_partition_tag,memory_tag,(void **)&eitdb_string);
                    memcpy((char*)eitdb_string,(char *)current_eitdb_event_info.extended_synopsis,src_length );
                }

                break;
            }
            default:
            {
                status = NOT_OK;
                break;
            }
        }
        if (EITDB_ConvertEncTypeDVBToUTF8(pStr, eitdb_string, src_length, buff_length) != OK)
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," Assigned Default string without UTF8 conversion"));
        }
        CMIMemoryUnlockInPartition(f_epgcont_partition_tag,memory_tag);
        CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&memory_tag);
    }
    else
    {
        status = NOT_OK;
    }
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EITDB_GetPropLong
 *  Description   : Called to fetch property values from the global structure 'current_eitdb_event_info'
 *                  whose data type is long
 *
 *  Parameters    : [in]session_handle => Session handle
 *                  [in]instance => The instance of the property
 *                  [in]event_id => The event for which the property value needs to be fetched
 *                  [in]prop_id => The property for which value needs to be fetched
 *                  [out]*pVal => The structure where the value will be passed
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS EITDB_GetPropLong(_in_ const EITDB_SESSION_HANDLE session_handle,_in_ ULONG instance,
                         _in_ void *event_id,_in_ EITDB_EVENT_PROPERTY prop_id,
                         _out_ ULONG *pVal )
{
    EITDB_FUNC_ENTRY();
    *pVal = 0;
    EITDB_FUNC_EXIT(OK);
    return OK;
}


/*******************************************************************************
 *  Function Name : EITDB_FreeSessionTags
 *  Description   : Called to release the memory acquired for storing the service
 *                  and event refs from the search query
 *
 *  Parameters    : [in]session_handle => Session handle
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EITDB_FreeSessionTags(EITDB_SESSION_DATA *session_data)
{
    EITDB_FUNC_ENTRY();
    if(session_data->service_list_tag != NULL)
    {
        CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&session_data->service_list_tag);
        session_data->service_list_tag = NULL;
    }
    if(session_data->event_list_tag != NULL)
    {
        CMIMemoryReleaseInPartition(f_epgcont_partition_tag,&session_data->event_list_tag);
        session_data->event_list_tag = NULL;
    }
    EITDB_FUNC_EXIT(OK);
}

/*******************************************************************************
 *  Function Name : EITDB_ConvertMJDtoYMD
 *  Description   : Interface to convert MJD to YMD
 *
 *  Parameters    : [in]mjd => Date in MJD
 *                  [out]*year => Year of the date
 *                  [out]*month => Month of the date
 *                  [out]*day => Day of the date
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EITDB_ConvertMJDtoYMD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day)
{
    EITDB_FUNC_ENTRY();
    MjdToYMD(mjd,year,month,day);
    (*month)++;
    *year += 1900;
    EITDB_FUNC_EXIT(OK);
}

/*******************************************************************************
 *  Function Name : EITDB_ConvertSecsToHMS
 *  Description   : Interface to convert Seconds to Hour,Mins and Secs
 *
 *  Parameters    : [in]mutc => Seconds to convert
 *                  [out]*hour => Hour
 *                  [out]*min => Minute
 *                  [out]*sec => Seconds
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EITDB_ConvertSecsToHMS(ULONG mutc,UBYTE *hour,UBYTE *min,UBYTE *sec)
{
    EITDB_FUNC_ENTRY();
    ConvertSecsToHMS(mutc,hour,min,sec);
    EITDB_FUNC_EXIT(OK);
}


/*******************************************************************************
 *  Function Name : EITDB_CalculateNDSTimeDiff
 *  Description   : Interface to calculate difference between two times in seconds
 *
 *  Parameters    : [in]time1 => First time parameter
 *                  [in]time2 => Second time parameter
 *                  [out]sec_diff => The result in second on performing time1-time2
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EITDB_CalculateNDSTimeDiff(NDS_TIME *time1,NDS_TIME *time2,LONG *sec_diff)
{
    EITDB_FUNC_ENTRY();
    CalculateNDSTimeDiff(time1,time2,sec_diff);
    EITDB_FUNC_EXIT(OK);
}

/*******************************************************************************
 *  Function Name : EITDB_ConvertEncTypeDVBToUTF8
 *  Description   : Function to convert the DVB string to UTF8 string
 *
 *  Parameters    : [out] dest_string => Output string, UTF8 formatted
 *                  [in]src_string => Input string, this will be of any encode type with DVB prefix
 *                  [in]src_length => src length
 *                  [in]dest_buffer_len => String length of input string
 *  Changes       :
 *  Returns       : Status OK --    Conversion to UTF8 Success
 *                 :Status NOT-OK -- Conversion to UTF8 not Done. Src string will be copied to dest_string
 ******************************************************************************/
STATUS EITDB_ConvertEncTypeDVBToUTF8(UBYTE* dest_string, UBYTE* src_string, USHORT src_length, USHORT dest_buffer_len)
{
    STATUS return_status=NOT_OK;
    SYSTEMSTRING_Encoding encoding_type = SYSTEMSTRING_ENCODING_DVB;
    ULONG string_length =0;
    UBYTE prefix_length = 0;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Handle sys_string_hdl;

    if (src_string != NULL)
    {
        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(src_string,
                                     src_length,
                                     encoding_type,
                                     SYSTEMLANG_ISO639_any,
                                     true,
                                     &sys_string_hdl))
        {
             EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," SYSTEMSTRING_CreateLong failed "));
        }
        else
        {
            /* Using the DVB SystemString Get the Encoding type and create system string of that Encoding Type*/
            status = SYSTEMSTRING_GetEncoding(sys_string_hdl, &encoding_type);
            status = SYSTEMSTRING_GetPrefixLength(sys_string_hdl, &prefix_length);

            if(prefix_length)
            {
                src_string += prefix_length; /* Skip the DVB Prefix */
                src_length -= prefix_length; /* CQ1719414*/
            }
            status = SYSTEMSTRING_Destroy(sys_string_hdl);

            if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(src_string,
                                         src_length,
                                         encoding_type,
                                         SYSTEMLANG_ISO639_any,
                                         true,
                                         &sys_string_hdl))
            {
                 EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," SYSTEMSTRING_CreateLong failed"));
            }
            else
            {
                status  = SYSTEMSTRING_GetBytes(sys_string_hdl,
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    dest_buffer_len,
                                    (uint32_t *)&string_length,
                                    dest_string);
                if(SYSTEMSTRING_STATUS_OK == status )
                {
                    return_status = OK;
                }
                else
                {
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," SystemString GetBytes Failed"));
                }

                SYSTEMSTRING_Destroy(sys_string_hdl);
            }
        }
    }

    return return_status;
}

