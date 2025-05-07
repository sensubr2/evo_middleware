/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : DVBSI
*  File Name        :
*  Author           : Rohit Ballurgi
*  Originated       : 18/9/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "eitscan.h"
#include "eitsc.h"

#include "crcommon.h"

#include "rtc.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "si_nq.h"
#include "oob.h"
#include "eitevent.h"
#include "ca_core.h"
#include "cal_sienq.h"
#include "content_list.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#ifdef IP_CMDC_SI_CLIENT
#include "crcommon.h"
#include "mem_obj.h"
#include "cal_common.h"
#endif /* IP_CMDC_SI_CLIENT */

#ifdef ENABLE_CONTENT_LIST_SUPPORT
#ifdef NO_DURATION_ROUNDING
#define CALCULATE_EVENT_END_TIME(start_time, duration_rating) ((ULONG)start_time + ((((ULONG)duration_rating) >> DIS_DURATION_SHIFT )/DIS_START_TIME_OFFSET))
#else
#define CALCULATE_EVENT_END_TIME(start_time, duration_rating) ((ULONG)start_time + ((((ULONG)duration_rating) >> DIS_DURATION_SHIFT ) * (DIS_DURATION_OFFSET / DIS_START_TIME_OFFSET)) )
#endif

/************************   Function pointers   ******************************/
typedef BYTE (*CompareFunction)(void *,ULONG,ULONG);
typedef void (*SwapFunction)(void *,ULONG,ULONG);


/********************  Static function declarations   ************************/
static ULONG GetDvbContentList(CONTENT_LIST_REQUEST *cl_request,
                               ULONG max_events_required,
                               MEMORY_OBJECT *resp_block);

static STATUS PrepareBatServiceList(USHORT bouquet_id,
                                    SERVICE_REF *service_list,
                                    USHORT *max_num_of_services);

static ULONG GetServiceListContents(SERVICE_REF *service_list, 
                                    ULONG num_of_services,
                                    NDS_TIME *start_date_time,
                                    NDS_TIME *end_date_time,
                                    ULONG ax_events_required,
                                    MEMORY_OBJECT *resp_block,
                                    UBYTE filter_content,
                                    UBYTE present_following);


static void GetServiceContents(const SERVICE_REF *service_ref,
                               NDS_TIME *start_date_time,
                               NDS_TIME *end_date_time,
                               CONTENT_RESPONSE *content_response,
                               ULONG *num_of_contents_copied,
                               ULONG max_events_required,
                               UBYTE filter_content,
                               UBYTE present_following);

static STATUS GetFilteredContent(const SERVICE_REF *service_ref,
                                 CONTENT_RESPONSE *content_info,
                                 CONTENT_RESPONSE *content_response,
                                 ULONG *num_of_contents_copied,
                                 UBYTE filter_content,
                                 UBYTE present_following,
                                 NDS_TIME *request_end_time);

static STATUS FilterAndCopyContent(const SERVICE_REF *service_ref,
                                     const CONTENT_RESPONSE *content_info,
                                   CONTENT_RESPONSE *content_response,
                                   UBYTE filter_content,
                                   ULONG *num_of_contents_copied,
                                   NDS_TIME *request_end_time);


static STATUS GetInBandContent(const SERVICE_REF *service_reference,
                               UBYTE present_following,
                               ULONG max_size,
                               CONTENT_RESPONSE *content_info,
                               BOOLEAN first_event);

static STATUS ProcessSchContentPresent(EIT_NORM_DATA_HEADER *norm_data_header, ULONG max_size,
                                       CONTENT_RESPONSE *content_info, DIS_SEARCH_TIMES *search);

static STATUS ProcessSchInterContentPresent(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                            ULONG max_size,
                                            CONTENT_RESPONSE *content_info,
                                            DIS_SEARCH_TIMES *search);

static STATUS ProcessSchInterContentFollowing(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                              ULONG max_size,
                                              CONTENT_RESPONSE *content_info,
                                              DIS_SEARCH_TIMES *search,
                                              BOOLEAN first_event);

static STATUS CopyNormContentOut(CONTENT_RESPONSE *content_info, USHORT event_offset,
                                 ULONG max_size, EIT_NORM_DATA_HEADER *norm_data_header);
                                    
static STATUS CopyInterContentOut(CONTENT_RESPONSE *content_info, 
                                  EIT_NORM_INTERMEDIATE *actual_event,
                                  ULONG max_size, 
                                  EIT_INTERMEDIATE_DATA_HEADER *inter_header);

static BOOLEAN CheckIfContentInRequiredTime(CONTENT_RESPONSE *content_info, 
                                            NDS_TIME *search_time_date);

static STATUS GetLastContentOfSubtable(TID_EXTENSIONS* tid_extensions,
                                        CONTENT_RESPONSE *content_info, 
                                        ULONG max_size, 
                                        USHORT mjd_start_day);

static void SortDvbContentList(MEMORY_OBJECT *cl_resp, 
                               ULONG num_of_contents, 
                               USHORT flags);

static CompareFunction GetSortCompareFunction(USHORT flags);

static void Sort_contents(void *p_list,
                          ULONG max_events,
                          CompareFunction cmp_func,
                          SwapFunction swp_func,
                          SORT_ORDER sort);

static BYTE CompGridContentListName(void *p_content_list,
                                  ULONG event_one,
                                  ULONG event_two);

static BYTE CompGridContentListTime(void *p_content_list,
                                    ULONG event_one,
                                    ULONG event_two);

static void SwapContentsInContentList(void *p_content_list,
                                      ULONG event_one,
                                      ULONG event_two);

static STATUS ProcessSchContentFollowing(EIT_NORM_DATA_HEADER *norm_data_header,
                                         ULONG max_size,
                                         CONTENT_RESPONSE *content_info,
                                         DIS_SEARCH_TIMES *search,
                                         BOOLEAN first_event);
static BOOLEAN IsContentOutOfScope(NDS_TIME *content_start_time, NDS_TIME *request_end_time);
static BOOLEAN ContentFilterPass(UBYTE filter_content, UBYTE content_genre);
static void GetContentInfoTimeFromNDSTime(const NDS_TIME *in_time, CONTENT_RESPONSE * content_info);

extern STATUS GetEventName(EIT_NORM_DATA_HEADER *norm_data_header,
                           USHORT offset,
                           UBYTE *p_name,
                           USHORT name_length);

extern USHORT GetFirstInterDayEvent(EIT_NORM_INTERMEDIATE **event,
                                    EIT_INTERMEDIATE_DATA_HEADER *inter_header,
                                    UBYTE day_offset);

extern USHORT GetInterLastDayEvent( EIT_INTERMEDIATE_DATA_HEADER *inter_header,
    USHORT day_offset, EIT_NORM_INTERMEDIATE **event);

extern USHORT GetLastDayEvent(EIT_NORM_DATA_HEADER *norm_data_header, USHORT day_offset);

extern STATUS GetInterLastEventOfSubtable(EIT_NORM_INTERMEDIATE **event,
    EIT_INTERMEDIATE_DATA_HEADER *inter_header);

extern void GetInterEventName(EIT_INTERMEDIATE_DATA_HEADER *inter_header,
                              EIT_NORM_INTERMEDIATE *event,
                              UBYTE *p_name,
                              USHORT name_length);

static void getFirstContentStartTime(NDS_TIME *start_date_time,CONTENT_RESPONSE *content_info);

static void GetNDSTimeFromContentInfoTime(NDS_TIME *out_time, const CONTENT_RESPONSE * content_info);


/******************************************************************************
 *
 *  Function Name : ExtractAndProcessDvbContentList
 *  Description   : Extracts dvb content list from dvb si cache
 *
 *  Params        : [In] USHORT asyc_cl_session_id,
 *                  [In] UBYTE next_handle_indx,
 *                  [In] ContentListHandleCb callback
 *  Returns       : none
 *
 ******************************************************************************/
void ExtractAndProcessDvbContentList(USHORT asyc_cl_session_id,
                                     UBYTE next_handle_indx,
                                     ContentListHandleCb callback)
{
    MEMORY_OBJECT resp_block = {0};
    ULONG max_events_required = 0;
    CONTENT_LIST_REQUEST cl_request;
    ULONG num_of_contents_copied = 0;
    STATUS status = NOT_OK;

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractAndProcessDvbContentList",
                      "asyc_cl_session_id %u next_handle_indx %u",asyc_cl_session_id,next_handle_indx));
    
    /* Step 1: Extract parameters from async content list session */
    if(OK == ExtractClReqParamsFromClSession(&cl_request, asyc_cl_session_id))
    {    
        /* Step 2: Get response memory */
        max_events_required = cl_request.max_contents - cl_request.num_of_contents_copied;   
    
        CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractAndProcessDvbContentList",
                          "max_events_required from DVB %u ", max_events_required));      
        
        if(OK == ContentListMemoryRequest(max_events_required, &resp_block))
        {
            /* Step 3: Get content list */
            num_of_contents_copied = GetDvbContentList(&cl_request,max_events_required,&resp_block);
            
            CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractAndProcessDvbContentList",
                              "num_of_contents_copied %u", num_of_contents_copied));

            /* Step 4: Sort */
            if(0 < num_of_contents_copied)
            {
                SortDvbContentList(&resp_block, num_of_contents_copied, cl_request.flags);

                /* Step 5: Update content list session with dvb content list response */
                status = UpdateClSessionWithClResponse(asyc_cl_session_id,
                                                       &resp_block,
                                                       num_of_contents_copied);            
            }
            
            if(OK != status)
            {
                ContentListMemoryRelease(&resp_block);
            }
        }
    }    
    
    /* Step 6: Do callback 'ContentListHandleCallback()' */
    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractAndProcessDvbContentList","Doing callback"));
    
    callback(next_handle_indx, asyc_cl_session_id);
}


/******************************************************************************
 *
 *  Function Name : GetDvbContentList
 *  Description   : Gets DVB content list
 *
 *  Params        : [In]  CONTENT_LIST_REQUEST *cl_request,
 *                  [In]  ULONG max_events_required,
 *                  [Out] MEMORY_OBJECT *resp_block)
 *  Returns       : ULONG num_of_contents_copied
 *
 ******************************************************************************/
static ULONG GetDvbContentList(CONTENT_LIST_REQUEST *cl_request,
                               ULONG max_events_required,
                               MEMORY_OBJECT *resp_block)
{
    USHORT bouquet_id = 0;
    USHORT num_of_services = MAX_CONTENT_LIST_SERVICES;
    ULONG num_of_contents_copied = 0;
    UBYTE filter_content = 0;
    UBYTE present_following = 0;

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetDvbContentList","Entry"));
    
    if((0 == cl_request->num_of_services)&&
       (OK == GetBouquetIdBySourceType(SATELLITE_FRONTEND, &bouquet_id)))
    {   
        /* If in case application has not given list of services, then we prepare it referring BAT */
        
        (void)PrepareBatServiceList(bouquet_id,
                                    &cl_request->service_list[0],
                                    &num_of_services);

        cl_request->num_of_services = num_of_services;
    }

    /* Fetch request specifications i,e filter content, present following */
    filter_content = MaskFilterContentLowerNibble(cl_request->flags, cl_request->filter_content);
    present_following = IncludeCurrentContent(cl_request->flags);
    
    num_of_contents_copied = GetServiceListContents(&cl_request->service_list[0],
                                                    cl_request->num_of_services,
                                                    &cl_request->start_date_time,
                                                    &cl_request->end_date_time,
                                                    max_events_required,
                                                    resp_block,
                                                    filter_content,
                                                    present_following);

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetDvbContentList","Exit num_of_contents_copied %u",num_of_contents_copied));
        
    return num_of_contents_copied;
}


/******************************************************************************
 *
 *  Function Name : PrepareBatServiceList
 *  Description   : Prepares a service list from BAT
 *
 *  Params        :[In]  USHORT bouquet_id,
 *                 [Out] SERVICE_REF *service_list,
 *                 [In]  ULONG *max_num_of_services
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS PrepareBatServiceList(USHORT bouquet_id,
                                    SERVICE_REF *service_list,
                                    USHORT *max_num_of_services)
{
    STATUS ret_status = NOT_OK;
    USHORT num_of_services = 0;
    USHORT service_count = 0;
    
    ret_status = APINumBouquetServices(ST_ALL_TYPES,
                                       bouquet_id,
                                       &num_of_services);

    if(num_of_services > *max_num_of_services)
    {
        num_of_services = *max_num_of_services;
    }

    if(0 < num_of_services)
    {
        while((OK == ret_status)&&
              (service_count < num_of_services))
        {
            ret_status = APIBouquetServiceRef(ST_ALL_TYPES, 
                                              bouquet_id, 
                                              service_count, 
                                              &service_list[service_count]);

            if(OK == ret_status)
            {
                /* will exit from the loop if ret_status is not ok */
                service_count++;
            }
        }
    }

    *max_num_of_services = service_count;

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : GetServiceListContents
 *  Description   : Gets contents
 *
 *  Returns       : ULONG num_of_contents_copied
 *
 ******************************************************************************/
static ULONG GetServiceListContents(SERVICE_REF *service_list, 
                                    ULONG num_of_services,
                                    NDS_TIME *start_date_time,
                                    NDS_TIME *end_date_time,
                                    ULONG max_events_required,
                                    MEMORY_OBJECT *resp_block,
                                    UBYTE filter_content,
                                    UBYTE present_following)
{
    ULONG indx = 0;
    ULONG num_of_contents_copied = 0;
    CONTENT_RESPONSE *content_response = NULL;

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "GetServiceListContents",
                      "Entry max_events_required %u num_of_services %u",
                      max_events_required,
                      num_of_services));

    content_response = resp_block->ptr;

    if(NULL != content_response)
    {
        for(indx = 0; indx < num_of_services; indx++)
        {            
#ifdef IP_CMDC_SI_CLIENT
            if(OK != IsServiceAvailableInCAL(&service_list[indx]))
#endif /* IP_CMDC_SI_CLIENT */
            {                
                GetServiceContents(&service_list[indx],
                                   start_date_time,
                                   end_date_time,
                                   content_response,
                                   &num_of_contents_copied,
                                   max_events_required,
                                   filter_content,
                                   present_following);
            }
        }
    }

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "GetServiceListContents",
                      "Exit num_of_contents_copied %u",
                      num_of_contents_copied));
    
    return num_of_contents_copied;
}


/******************************************************************************
 *
 *  Function Name : getFirstContentStartTime
 *  Description   : Gets content start time 
 *
 *  Params        : [Out] NDS_TIME *start_date_time,
 *                  [In]  CONTENT_RESPONSE *content_info
 *  Returns       : none
 *
 ******************************************************************************/
static void getFirstContentStartTime(NDS_TIME *start_date_time,CONTENT_RESPONSE *content_info)
{
    if(0 == start_date_time->mjd)
    {
        GetUtcNdsCurrentTime(start_date_time);                
    }
    
    GetContentInfoTimeFromNDSTime(start_date_time,content_info);    
}


/******************************************************************************
 *
 *  Function Name : GetContentInfoTimeFromNDSTime
 *  Description   : Gets content start day and time
 *
 *  Params        : [Out] const NDS_TIME *in_time, 
 *                  [In]  CONTENT_RESPONSE * content_info
 *  Returns       : none
 *
 ******************************************************************************/
static void GetContentInfoTimeFromNDSTime(const NDS_TIME *in_time, CONTENT_RESPONSE * content_info)
{
    content_info->content_start_day = in_time->mjd;
    content_info->content_start_time = in_time->mutc;
}


/******************************************************************************
 *
 *  Function Name : GetNDSTimeFromContentInfoTime
 *  Description   : Gets content time in nds format
 *  Returns       : none
 *
 ******************************************************************************/
static void GetNDSTimeFromContentInfoTime(NDS_TIME *out_time, const CONTENT_RESPONSE * content_info)
{
    out_time->mjd = content_info->content_start_day;
    out_time->mutc = content_info->content_start_time;
}


/******************************************************************************
 *
 *  Function Name : IsContentOutOfScope
 *  Description   : Checks the scope of the content
 *
 *  Params        : [In] NDS_TIME *content_start_time, 
 *                  [In] NDS_TIME *request_end_time
 *  Returns       : BOOLEAN out_of_scope true: out of scope
 *
 ******************************************************************************/
static BOOLEAN IsContentOutOfScope(NDS_TIME *content_start_time, NDS_TIME *request_end_time)
{
    BOOLEAN out_of_scope = FALSE;
    TIME_STAMP content_time_stamp = ConvertNdsTimeToTimeStamp(content_start_time);
    TIME_STAMP request_end_time_stamp = ConvertNdsTimeToTimeStamp(request_end_time);

    if((0 < request_end_time->mjd)&&
       (0 < request_end_time->mutc)&&
       (content_time_stamp >= request_end_time_stamp))
    {
        out_of_scope = TRUE; /* Content out of scope */
    }    
        
    return out_of_scope;
}


/******************************************************************************
 *
 *  Function Name : GetServiceContents
 *  Description   : Gets content list for the requested service
 *  Returns       : none
 *
 ******************************************************************************/
static void GetServiceContents(const SERVICE_REF *service_ref,
                               NDS_TIME *start_date_time,
                               NDS_TIME *end_date_time,
                               CONTENT_RESPONSE *content_response,
                               ULONG *num_of_contents_copied,
                               ULONG max_events_required,
                               UBYTE filter_content,
                               UBYTE present_following)
{
    STATUS status = OK;
    CONTENT_RESPONSE content_info;
    NDS_TIME temp_time;

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "GetServiceContents",
                      "Entry service_ref %u %u %u",
                      service_ref->service_id,
                      service_ref->transport_stream_id,
                      service_ref->original_network_id));
        
    (void)memset((void*)&content_info, 0 , sizeof(content_info));

    getFirstContentStartTime(start_date_time, &content_info);

    GetNDSTimeFromContentInfoTime(&temp_time, &content_info);
    
    while(((*num_of_contents_copied) < max_events_required)&&
          (OK == status))
    {            
        /* if request_end_time is zero, it should be ignored */
        if(TRUE == IsContentOutOfScope(&temp_time, end_date_time))          
        {
            /* Content out of scope */
            CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetServiceContents","Content out of scope"));    
            
            break;
        }

        status = GetFilteredContent(service_ref,
                                    &content_info,
                                    content_response,
                                    num_of_contents_copied,
                                    filter_content,
                                    present_following,
                                    end_date_time);

        if(OK == status)        
        {
            if(0 == content_info.content_duration)
            {
                status = NOT_OK;
            }

            GetNDSTimeFromContentInfoTime(&temp_time, &content_info);
            
            /* Get time of next content */
            AddSecondsToNdsTime(&temp_time, (LONG)content_info.content_duration);

            (void)memset((void*)&content_info, 0 , sizeof(content_info));

            GetContentInfoTimeFromNDSTime(&temp_time, &content_info);
        }
    }    

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetServiceContents","Exit num_of_contents_copied %u",(*num_of_contents_copied)));    
}


/******************************************************************************
 *
 *  Function Name : GetFilteredContent
 *  Description   : Gets filtered content
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS GetFilteredContent(const SERVICE_REF *service_ref,
                                 CONTENT_RESPONSE *content_info,
                                 CONTENT_RESPONSE *content_response,
                                 ULONG *num_of_contents_copied,
                                 UBYTE filter_content,
                                 UBYTE present_following,
                                 NDS_TIME *request_end_time)
{
    STATUS ret_status = NOT_OK;

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetFilteredContent","Entry"));

    content_info->content_name[0] = STRING_TERMINATOR;
    
    ret_status = GetInBandContent(service_ref,
                                  present_following,
                                  sizeof(content_response->content_name),
                                  content_info,
                                  TRUE);

    if(OK == ret_status)
    {
        ret_status = FilterAndCopyContent(service_ref,
                                          content_info,
                                          content_response,
                                          filter_content,
                                          num_of_contents_copied,
                                          request_end_time);
    }

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetFilteredContent","Exit ret_status 0x%x num_of_contents_copied %u",
                        (ret_status),(*num_of_contents_copied)));

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : ContentFilterPass
 *  Description   : Filter content
 *
 *  Params        : [In] UBYTE filter_content, 
 *                  [In] UBYTE content_genre
 *  Returns       : BOOLEAN filter_pass true: filter pass
 *
 ******************************************************************************/
static BOOLEAN ContentFilterPass(UBYTE filter_content, UBYTE content_genre)
{
    BOOLEAN filter_pass = FALSE;

    /* ULive01733536: Getting content list when filter content is set to 0*/
    if((0x00 == filter_content) ||
       ((0x0F == (filter_content | 0x0F)) && (filter_content == (content_genre & 0x0F))) ||
       ((0xF0 == (filter_content | 0xF0)) && (filter_content == (content_genre & 0xF0))) ||
       (filter_content == content_genre))
    {
        filter_pass = TRUE;
    }

    return filter_pass;
}


/******************************************************************************
 *
 *  Function Name : FilterAndCopyContent
 *  Description   : Filter the content
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS FilterAndCopyContent(const SERVICE_REF *service_ref,
                                   const CONTENT_RESPONSE *content_info,
                                   CONTENT_RESPONSE *content_response,
                                   UBYTE filter_content,
                                   ULONG *num_of_contents_copied,
                                   NDS_TIME *request_end_time)
{
    NDS_TIME content_start_time;
    STATUS ret_status = OK;
    
    GetNDSTimeFromContentInfoTime(&content_start_time, content_info);

    if(TRUE == IsContentOutOfScope(&content_start_time, request_end_time))
    {
        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"FilterAndCopyContent","content out of scope"));

        ret_status = NOT_OK;
    }
    else if(TRUE == ContentFilterPass(filter_content, content_info->content_genre))
    {
        (void)memcpy((void*)&content_response[*num_of_contents_copied],
                     (void*)content_info,
                     (sizeof(CONTENT_RESPONSE)));

        CopyServiceRefFromSourceToDest(&content_response[*num_of_contents_copied].service_ref,
                                       service_ref,
                                       1);

        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,
                             INS_FILE_LINE,
                             "FilterAndCopyContent",
                             "ev_id %u service_ref %u %u %u ev_start_time %u ev_duration %u ev_name %s",
                             content_response[*num_of_contents_copied].content_id,
                             content_response[*num_of_contents_copied].service_ref.service_id,
                             content_response[*num_of_contents_copied].service_ref.transport_stream_id,
                             content_response[*num_of_contents_copied].service_ref.original_network_id,
                             content_response[*num_of_contents_copied].content_start_time,
                             content_response[*num_of_contents_copied].content_duration,
                             content_response[*num_of_contents_copied].content_name));

        
        (*num_of_contents_copied)++;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetInBandContent
 *  Description   : This function will retrieve information about a single
 *                : event and write it into the content_info structure from the
 *                : STB schedule cache
 *
 *  Parameters    : SERVICE_REF *service_reference
 *                :     - service to enquire about
 *                : UBYTE present_following
 *                :     - include the present event in the response or not
 *                : UBYTE max_size
 *                :     - max event name length of each grid event element
 *                : GENRE_SCH_GRID_EVENT *content_info
 *                :     - event structure to write too
 *
 *  Changes       : content_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS GetInBandContent(const SERVICE_REF *service_reference,
                               UBYTE present_following,
                               ULONG max_size,
                               CONTENT_RESPONSE *content_info,
                               BOOLEAN first_event )
{
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_header;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    DIS_SEARCH_TIMES search;
    USHORT start_date;
    STATUS status;
    NDS_TIME event_time_date;
    BOOLEAN locate_subtable = TRUE;

    /* Store gridevent time and data in case we want to return error */
    USHORT tempStartDay = content_info->content_start_day;
    ULONG tempStartTime = content_info->content_start_time;

    event_time_date.mjd = content_info->content_start_day;
    event_time_date.mutc = content_info->content_start_time;

    tid_extensions.table_id_extension_1 = service_reference->service_id;
    tid_extensions.table_id_extension_2 = service_reference->transport_stream_id;
    tid_extensions.table_id_extension_3 = service_reference->original_network_id;
    tid_extensions.sub_table_id_mask = EXTENSIONS_123;

    status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);

    if (status == OK)
    {
        search.present_following = present_following;
        search.requested_time = (content_info->content_start_time / DIS_START_TIME_OFFSET);

        status = LocateEitSchedSubTable(&access, &tid_extensions, content_info->content_start_day, NORM_EITSC_DATA);

        do
        {
            if ((status == OK) && ((status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date)) == OK))
            {
                CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInBandContent", "EIT Final Data"));
                
                if (content_info->content_start_day < start_date)
                {
                    /* This can only happen if we call LocateNextSubtable
                       for following event*/
                    content_info->content_start_day = start_date;
                    search.requested_time = 0;
                }
                /* get day offset, should = 0 - 3 */
                search.day = content_info->content_start_day - start_date;
                if(present_following == SI_PRESENT_EVENT)
                {
                    status = ProcessSchContentPresent(norm_data_header, max_size, content_info, &search);
                }
                else
                {
                    status = ProcessSchContentFollowing (
                                    norm_data_header,
                                    max_size,
                                    content_info,
                                    &search,
                                    first_event );
                }

                UnlockEitSubtableData(&access);
            }
            /* try intermediate data */
            else
            {
                /* This condition will be checked for first time only */
                if(locate_subtable == TRUE)
                {
                    status = LocateEitSchedSubTable(&access, &tid_extensions, content_info->content_start_day, INTER_EITSC_DATA);

                    /* Unable to find both Norm and Inter EIT subtable data */
                    if(status != OK)
                    {
#ifdef ENABLE_OOB_SUPPORT
                        if(status != DB_REQUEST_SI_ON_DEMAND)
                        {
                            status = WARN_SERVICE_NOT_AVAILABLE;
                        }
#elif defined (IP_CMDC_SI_CLIENT)
                        if(status != DB_REQUEST_SI_ON_DEMAND)
                        {
                            status = WARN_SERVICE_NOT_AVAILABLE;
                        }                        
#endif /* ENABLE_OOB_SUPPORT */
                    }
                }
                else
                {
                    status = OK;
                }

                if(status == OK)
                {
                    status = LockEitSubtableInterData(&access, (void**)&inter_header, &start_date);
                    if (status == OK)
                    {
                        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInBandContent", "EIT Inter Data"));

                        if (content_info->content_start_day < start_date)
                        {
                            /* This can only happen if we call LocateNextSubtable
                               for following event*/
                            content_info->content_start_day = start_date;
                            search.requested_time = 0;
                        }
                        /* get day offset, should = 0 - 3 */
                        search.day = content_info->content_start_day - start_date;
                        if(present_following == SI_PRESENT_EVENT)
                        {
                            status = ProcessSchInterContentPresent(inter_header, max_size, content_info, &search);
                        }
                        else
                        {
                            status = ProcessSchInterContentFollowing (
                                            inter_header,
                                            max_size,
                                            content_info,
                                            &search,
                                            first_event);
                        }

#ifdef ENABLE_OOB_SUPPORT
                        if(status != OK)
                        {
                            status = DB_REQUEST_SI_ON_DEMAND;
                        }
#elif defined (IP_CMDC_SI_CLIENT)
                        if(status != OK)
                        {
                            status = DB_REQUEST_SI_ON_DEMAND;
                        }
#endif /* ENABLE_OOB_SUPPORT */

                        UnlockEitSubtableInterData(&access);
                    }
                }
            }

            /* Resetting locate_subtable to TRUE */
            locate_subtable = TRUE;

            if ((present_following != SI_PRESENT_EVENT) &&
                 ((status == WARN_NOT_AVAILABLE) || (status == WARN_EVENT_NOT_AVAILABLE)))
            {
                if (OK == LocateNextEitScSubTable(&access, &tid_extensions))
                {
                    status = OK;
                    locate_subtable = FALSE;
                }
            }
        }while((status == OK) && (locate_subtable == FALSE));

        if ((status != OK) && (present_following == SI_PRESENT_EVENT))
        {
            /* In all cases try out last event of last subtable.
             * In case this function gets called for days 0_3
             * sub_table, there won't be sub_table corresponding to
             * (mjd-4) day and GetLastContentOfSubtable does not return OK.
             * So there is no need to add any more logic to decide when
             * to call GetLastContentOfSubtable */
            if (GetLastContentOfSubtable(&tid_extensions, content_info,
                max_size, (event_time_date.mjd - 4)) == OK)
            {
                if (CheckIfContentInRequiredTime(content_info, &event_time_date) == TRUE)
                {
                    /* Found an event in last sub_table that runs till requested
                     * day and time */
                    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInBandContent", "CheckIfContentInRequiredTime Called"));

                    status = OK;
                }
            }
        }
        CloseTable(&access);
    }
    if (status != OK)
    {
        content_info->content_start_day = tempStartDay ;
        content_info->content_start_time = tempStartTime ;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchContentPresent
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :  OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
static STATUS ProcessSchContentPresent(EIT_NORM_DATA_HEADER *norm_data_header, ULONG max_size,
                                       CONTENT_RESPONSE *content_info, DIS_SEARCH_TIMES *search)
{
    STATUS status = WARN_NOT_AVAILABLE;
    ULONG event_end_time;
    USHORT current_offset;
    USHORT next_day_offset = EIT_DATA_INVALID;
    USHORT start_day_offset;
    EIT_EVT_NORM *start_of_events = NULL, *current_event = NULL;
    BOOLEAN found_event = FALSE;
    NDS_TIME event_time_date;
    USHORT last_day_last_event_offset = EIT_DATA_INVALID;

    event_time_date.mjd = content_info->content_start_day;
    event_time_date.mutc = search->requested_time*2;

    if (search->day < 4)
    {
        start_of_events = ((EIT_EVT_NORM*)(void*)&norm_data_header[1]);
        /* jump to start of the day we are interested in */
        current_offset = norm_data_header->day_first_event[search->day];

        if (current_offset == EIT_DATA_INVALID) /* No valid event starts on the search day */
        {
            /* Check if there is valid event previous day that spills to search day and time */
            while ((search->day > 0) && (last_day_last_event_offset == EIT_DATA_INVALID))
            {
                search->day--;
                content_info->content_start_day--;
                last_day_last_event_offset =  GetLastDayEvent(norm_data_header, search->day);
            }

            if (last_day_last_event_offset != EIT_DATA_INVALID)
            {
                /* There is an event starting at least a day before the currently
                 * requested search day */
                if (CopyNormContentOut(content_info, last_day_last_event_offset,
                    max_size, norm_data_header) == OK)
                {
                    /* Check if the event falls in required day and time */
                    if (CheckIfContentInRequiredTime(content_info, &event_time_date) == TRUE)/* Falls in required time */
                    {
                        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchContentPresent", "CheckIfContentInRequiredTime Called"));
                        status = OK;
                    }
                }
            }
        }
        else /* There is an event starting this day */
        {
            current_event = &start_of_events[current_offset];

            /* if the req_time is before the start of this days events*/
            if (search->requested_time < current_event->start_time)
            {
                /* if there are preceeding events - determine the day that the preceeding event falls on */
                if (current_offset > 0)
                {
                    current_offset--;
                    current_event = &start_of_events[current_offset];
                    event_end_time = CALCULATE_EVENT_END_TIME(current_event->start_time, current_event->duration_rating);

                    /* find previous day offset, because we could have a day missing in the middle */
                    for (start_day_offset = 4 ; start_day_offset > 0 ; start_day_offset--)
                    {
                        /* can do this because ref_event.event_offset will always be < EIT_DATA_INVALID */
                        /* EIT_DATA_INVALID = value of day_first_event[i] if there are no events for that day */
                        if (current_offset >= norm_data_header->day_first_event[start_day_offset - 1])
                        {
                            start_day_offset--; /* re-adjust start day */
                            break;
                        }
                    }
                    content_info->content_start_day -= (search->day - start_day_offset);

                    search->requested_time += (DIS_DAY_SEC_OFFSET * ((ULONG)search->day - start_day_offset));

                    if (search->requested_time < event_end_time)
                    {
                        found_event = TRUE;
                    }
                    else
                    {   /* to work the same way as current_offset comparison further down
                        when found_event is FALSE and other code path is used from:
                        'if (search->requested_time < current_event->start_time)' */
                        current_offset++;
                    }
                }
            }
            else
            {
                /* get next valid day offset - so we don't over run to next day in the events loop */
                while(search->day < 3)
                {
                    next_day_offset = norm_data_header->day_first_event[search->day+1];
                    if (next_day_offset != EIT_DATA_INVALID)
                    {
                        break;
                    }
                    search->day++;
                }
                /* run through events for this day */
                /* current event and offset should already = first event for this day */
                while( (current_event->start_time <= search->requested_time) &&
                        (current_offset < next_day_offset) &&
                        (current_offset < norm_data_header->events_stored))
                {
                    event_end_time = CALCULATE_EVENT_END_TIME(current_event->start_time, current_event->duration_rating);

                    /* should also work if req time is during last event and event duration runs into next day */
                    if (search->requested_time < event_end_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                    ++current_offset;
                    if (current_offset < norm_data_header->events_stored)
                    {
                        current_event = &start_of_events[current_offset];
                    }
                }
            }
            if (found_event == TRUE)
            {
                /*status = copy event out to content_info. Grid event start day is set before ProcessSchContentPresent() is called */
                status = CopyNormContentOut(content_info, current_offset, max_size, norm_data_header);
            }
            else
            {   /* if we have events left after the current
                   event then we have found a gap in events.
                   return WARN_EVENT_NOT_AVAILABLE so that
                   app does NOT display 'info not available' message */
                if (current_offset < norm_data_header->events_stored)
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
        }
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchInterContentPresent
 *  Description   : Runs through intermediate events to find present event for
 *                  given time
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header - pointer to
 *                  header of intermediate events memory block
 *
 *                  ULONG max_size - max size of output name string buffer
 *
 *                  GENRE_SCH_GRID_EVENT *grid_event - pointer to client struct
 *                      to copy event data too
 *
 *                  DIS_SEARCH_TIMES *search - struct containing time info to
 *                      perform search with
 *
 *  Changes       : grid_event variables
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
static STATUS ProcessSchInterContentPresent(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                            ULONG max_size,
                                            CONTENT_RESPONSE *content_info,
                                            DIS_SEARCH_TIMES *search)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *current_event = NULL;
    ULONG event_end_time;
    BOOLEAN found_event = FALSE;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count;
    NDS_TIME event_time_date;
    USHORT last_valid_event_day;

    event_time_date.mjd = content_info->content_start_day;
    event_time_date.mutc = search->requested_time * 2;

    if ((search->day < 4) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        start_of_events = ((EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1]);

        /* get first event for search day */
        event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)(search->day));

        if (event_count == EIT_DATA_INVALID) /* No valid event this day */
        {
            /* There may not be an event that starts this day. But there could be
            * an event that has started on previous day but has spilled to requested day.*/

            last_valid_event_day = search->day;

            while ((event_count == EIT_DATA_INVALID) && (last_valid_event_day > 0))
            {
                /* Loop until last event that starts before (search->day - 1) */
                last_valid_event_day--;
                content_info->content_start_day--;
                event_count = GetInterLastDayEvent(inter_data_header,last_valid_event_day,
                                                    &current_event);
            }

            if ((event_count != EIT_DATA_INVALID) && (current_event != NULL))
            {
                /* There is an event that starts before search->day */
                if (CopyInterContentOut(content_info, current_event, max_size, inter_data_header) == OK)
                {
                    if (CheckIfContentInRequiredTime(content_info, &event_time_date) == TRUE)
                    {
                        /* Check if the event falls in required time and day */
                        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchInterContentPresent", "CheckIfContentInRequiredTime Called"));
                        status = OK;
                    }
                }
            }
        }
        else /* Valid event present this day */
        {
            /* if the req_time is before the start of this days events */
            if ((current_event != NULL) && (search->requested_time < current_event->evt.start_time))
            {
                /* find first event of previous valid day and update search day and req_time  */
                event_count = EIT_DATA_INVALID;

                while ((search->day > 0) && (event_count == EIT_DATA_INVALID))
                {
                    search->day--;
                    content_info->content_start_day--;
                    search->requested_time += DIS_DAY_SEC_OFFSET;
                    /* get first event for search day */
                    event_count = GetFirstInterDayEvent(&current_event,
                                                        inter_data_header,
                                                        (UBYTE)(search->day));
                }
            }

            /* run through events for this day */
            /* current event and offset should already = first event for search day */
            while((NULL != current_event) && 
                  (current_event->evt.start_time <= search->requested_time) &&
                  (current_event->start_day == search->day) &&
                  (event_count < inter_data_header->events_stored))
            {
                event_end_time = CALCULATE_EVENT_END_TIME(current_event->evt.start_time, current_event->evt.duration_rating);

                if (search->requested_time < event_end_time)
                {
                    found_event = TRUE;
                    break;
                }
                if (current_event->next_event != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_event->next_event];
                }
                event_count++;
            }

            if (found_event == TRUE)
            {
                status = CopyInterContentOut(content_info, current_event, max_size, inter_data_header);
            }
            else
            {   /* if we have events left after the current
                event then we have found a gap in events.
                return WARN_EVENT_NOT_AVAILABLE so that
                app does NOT display 'info not available' message */
                if (event_count < inter_data_header->events_stored)
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
        }
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchInterContentFollowing
 *  Description   : Runs through intermediate events to find event following the
 *                  given time
 *
 *  Parameters    : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header - pointer to
 *                  header of intermediate events memory block
 *
 *                 ULONG max_size - max size of output name string buffer
 *
 *                 GENRE_SCH_GRID_EVENT *grid_event - pointer to client struct
 *                     to copy event data too
 *
 *                 DIS_SEARCH_TIMES *search - struct containing time info to
 *                     perform search with
 *
 *  Changes       : grid_event variables
 *  Returns       : OK, WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
static STATUS ProcessSchInterContentFollowing(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
                                              ULONG max_size,
                                              CONTENT_RESPONSE *content_info,
                                              DIS_SEARCH_TIMES *search,
                                              BOOLEAN first_event)
{
    EIT_NORM_INTERMEDIATE *start_of_events = NULL, *current_event = NULL;
    BOOLEAN found_event = FALSE;
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT event_count;

    if ((search->day < 4) &&
        (inter_data_header->first_event != EIT_DATA_INVALID))
    {
        start_of_events = ((EIT_NORM_INTERMEDIATE*)(void*)&inter_data_header[1]);

        /* get first event for search day */
        event_count = GetFirstInterDayEvent(&current_event, inter_data_header, (UBYTE)(search->day));

        if ((current_event != NULL) && (event_count != EIT_DATA_INVALID))
        {
            /* run through events for this day */
            while((current_event->start_day == search->day) &&
                   (event_count < inter_data_header->events_stored))
            {
                /*
                 * should also work if req time is during last event and event
                 * duration runs into next day
                 */
                if (first_event == TRUE)
                {
                    if (search->requested_time < current_event->evt.start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                else
                {
                    if (search->requested_time <= current_event->evt.start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }

                if (current_event->next_event != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_event->next_event];
                }
                event_count++;
            }

            if ((found_event == FALSE) && (event_count < inter_data_header->events_stored))
            {
                /*
                * got to end of day but not end of events without finding the event
                * so get next valid event current_event will already = next event
                * on next day, so set found to TRUE and increment day
                */
                content_info->content_start_day += (current_event->start_day - search->day);
                found_event = TRUE;
            }

            if ((current_event != NULL) && (found_event == TRUE))
            {
                status = CopyInterContentOut(content_info, current_event, max_size, inter_data_header);
            }
            else
            {
                if (event_count < inter_data_header->events_stored)
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
        }
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchContentFollowing
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :  OK, , WARN_NOT_AVAILABLE, WARN_EVENT_NOT_AVAILABLE
 *
 ******************************************************************************/
static STATUS ProcessSchContentFollowing(EIT_NORM_DATA_HEADER *norm_data_header,
                                         ULONG max_size,
                                         CONTENT_RESPONSE *content_info,
                                         DIS_SEARCH_TIMES *search,
                                         BOOLEAN first_event)
{
    STATUS status = WARN_NOT_AVAILABLE;
    USHORT current_offset;
    USHORT next_day_offset = EIT_DATA_INVALID;
    USHORT next_day_count = 0;
    EIT_EVT_NORM *current_event = NULL;
    EIT_EVT_NORM *start_of_events = NULL;
    BOOLEAN found_event = FALSE;

    if (search->day < 4)
    {
        start_of_events = ((EIT_EVT_NORM*)(void*)&norm_data_header[1]);
        current_offset = norm_data_header->day_first_event[search->day];

        if (current_offset != EIT_DATA_INVALID)
        {
            /* get next valid day offset - so we don't over run to next day in the events loop */
            while(((search->day + next_day_count) < 3) && (next_day_offset == EIT_DATA_INVALID))
            {
                next_day_count++;

                if((search->day + next_day_count) <= 3)
                {
                    next_day_offset = norm_data_header->day_first_event[search->day + next_day_count];
                }
            }
            /* run through events for this day */
            /* current event and offset should already = first event for this day */
            while((current_offset < next_day_offset) &&
                   (current_offset < norm_data_header->events_stored))
            {
                if (current_offset != EIT_DATA_INVALID)
                {
                    current_event = &start_of_events[current_offset];
                }

                /* should also work if req time is during last event and event duration runs into next day */
                if ((current_event != NULL) && (first_event == TRUE))
                {
                    if (search->requested_time < current_event->start_time)
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                else
                {
                    if ((current_event != NULL) && (search->requested_time <= current_event->start_time))
                    {
                        found_event = TRUE;
                        break;
                    }
                }
                current_offset++;
            }

            if ((found_event == FALSE) && (current_offset < norm_data_header->events_stored))
            {
                /* got to end of day without finding the event so get next valid event */
                /*current offset will already = next event, so set found to TRUE and increment day */
                content_info->content_start_day += next_day_count;
                found_event = TRUE;
            }

            if (found_event == TRUE)
            {
                /* status = copy event out to content_info. Remember that the start day is already set! */
                status = CopyNormContentOut(content_info, current_offset, max_size, norm_data_header);
            }
            else
            {
                if (current_offset < norm_data_header->events_stored)
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : CopyNormContentOut
 *  Description   :
 *
 *  Parameters    : content_info - pointer to structure to copy to
 *                  event_offset - offset by number of events into the memory block
 *                  max_size - max size of app string buffer
 *                  norm_data_header - pointer to start of 'locked' memory block
 *                                     containing the events
 *  Changes       : content_info->content_name
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS CopyNormContentOut(CONTENT_RESPONSE *content_info, USHORT event_offset,
                                 ULONG max_size, EIT_NORM_DATA_HEADER *norm_data_header)
{
    EIT_EVT_NORM *events_start = NULL, *actual_event = NULL;

    events_start = (EIT_EVT_NORM*)(void*)&norm_data_header[1];
    actual_event = &events_start[event_offset];

    content_info->content_start_time     = actual_event->start_time;
    content_info->content_start_time     *= DIS_START_TIME_OFFSET;
    content_info->content_id             = actual_event->event_id;
    content_info->content_genre          = actual_event->genre;
    content_info->content        = actual_event->content;
    content_info->content_rating         = (UBYTE)(actual_event ->duration_rating & DIS_RATING_MASK);
    content_info->content_duration       = (((ULONG)actual_event->duration_rating) >> DIS_DURATION_SHIFT);
    content_info->content_duration       *= DIS_DURATION_OFFSET;

    (void)GetEventName(norm_data_header, event_offset, content_info->content_name, (USHORT)max_size);

    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : CopyInterContentOut
 *  Description   :
 *
 *  Parameters    : content_info - pointer to structure to copy to
 *  Changes       : content_info->content_name
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS CopyInterContentOut(CONTENT_RESPONSE *content_info, 
                                  EIT_NORM_INTERMEDIATE *actual_event,
                                  ULONG max_size, 
                                  EIT_INTERMEDIATE_DATA_HEADER *inter_header)
{
    if(NULL != actual_event)
    {
        content_info->content_start_time     = actual_event->evt.start_time;
        content_info->content_start_time     *= DIS_START_TIME_OFFSET;
        content_info->content_id             = actual_event->evt.event_id;
        content_info->content_genre          = actual_event->evt.genre;
        content_info->content                = actual_event->evt.content;
        content_info->content_rating         = (UBYTE)(actual_event->evt.duration_rating & DIS_RATING_MASK);
        content_info->content_duration       = (((ULONG)actual_event->evt.duration_rating) >> DIS_DURATION_SHIFT);
        content_info->content_duration       *= DIS_DURATION_OFFSET;

        GetInterEventName(inter_header, actual_event, content_info->content_name, (USHORT)max_size);
    }
    
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : CheckIfContentInRequiredTime
 *  Description   : Returns TRUE if the given event lies in the specied time on given date.
 *
 *  Parameters    : content_info: IN: Pointer to grid event. Holds event information.
 *                : search: IN: Holds search parameters.
 *                : mjd_event_start_day: IN:
 *  Changes       :
 *  Returns       : EIT_DATA_INVALID or USHORT count of events searched
 *
 ******************************************************************************/
static BOOLEAN CheckIfContentInRequiredTime(CONTENT_RESPONSE *content_info, 
                                            NDS_TIME *search_time_date)
{
    ULONG event_end_time = 0;
    USHORT event_end_day = 0;
    BOOLEAN found_event = FALSE;

    /* No need to proceed if event start day is after requested day */
    if (search_time_date->mjd >= content_info->content_start_day)
    {
        /* Calculate event end day by adding duration to start day */
        event_end_day = content_info->content_start_day + (USHORT)(( content_info->content_start_time + content_info->content_duration)/DIS_DAY_SEC);

        /* The search day is on OR before event end day */
        if (search_time_date->mjd <= event_end_day)
        {
            /* Calculate event end time from the start of the day */
            event_end_time = ( content_info->content_start_time + content_info->content_duration)%DIS_DAY_SEC;

            CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfContentInRequiredTime", "Search Details: Date: %d Time: %d",
                search_time_date->mjd, search_time_date->mutc));

            CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfContentInRequiredTime", "Event Details: SD: %d ST: %d ED: %d ET: %d",
                 content_info->content_start_day, content_info->content_start_time,
                 event_end_day, event_end_time));

            if (event_end_day == content_info->content_start_day)
            {
                /* Event starts and ends on the same day. So compare
                 * 1. Start time
                 * 2. End time */
                 if ((search_time_date->mutc >= content_info->content_start_time) &&
                     (search_time_date->mutc < event_end_time))
                 {
                     CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfContentInRequiredTime", "Same day event: Basic Case"));
                     found_event = TRUE;
                 }
            }
            else
            {
                /* Event spans atleast 2 days */
                if ((search_time_date->mjd == content_info->content_start_day))
                {
                    /* Search day is event start day. Check if search time is after start time */
                    if (search_time_date->mutc >= content_info->content_start_time)
                    {
                        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfContentInRequiredTime", "Multiple days event: Start time case"));
                        found_event = TRUE;
                    }
                }
                else if (search_time_date->mjd == event_end_day)
                {
                    /* Search day is event end day. Check if search time in before end time */
                    if (search_time_date->mutc < event_end_time)
                    {
                        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfContentInRequiredTime", "Multiple days event: End time case"));
                        found_event = TRUE;
                    }
                }
                else
                {
                    /* By now it is proved that the event spans atleast 3 days because either
                     * start day or end day should have matched search day. So there is no need
                     * to compare time/day here as search day lies between start day and end day */
                     CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckIfContentInRequiredTime", "Multiple days event: Between start day and end day case"));
                     found_event = TRUE;
                }
            }
        }
    }

    return (found_event);
}


/*******************************************************************************
 *
 *  Function Name : GetLastContentOfSubtable
 *  Description   : Returns the last event of the requested sub_table.
 *                : The function checks in NORM data first and if information is
 *                : not available, checks INTER data.
 *  Parameters    : tid_extensions: IN: Table ID extensions.
 *                : last_event_of_previous_subtable: OUT: Last event of sub_table
 *                : max_size: IN: Max size of event name that can be stored in
 *                : pointer pointed by content_info->content_name.
 *                : mjd_start_day: IN: Sub_table start day that needs
 *  Changes       : last_event_of_previous_subtable
 *  Returns       : OK - Success
 *                : NOT_OK, etc - Failure
 *
 ******************************************************************************/
static STATUS GetLastContentOfSubtable(TID_EXTENSIONS* tid_extensions,
                                        CONTENT_RESPONSE *content_info, 
                                        ULONG max_size, 
                                        USHORT mjd_start_day)
{
    STATUS status = NOT_OK;
    EIT_NORM_DATA_HEADER *norm_data_header = NULL;
    EIT_INTERMEDIATE_DATA_HEADER *inter_header = NULL;
    EIT_NORM_INTERMEDIATE *event = NULL;
    USHORT day_offset, day_offset_of_last_event=EIT_DATA_INVALID;
    USHORT start_date;
    DB_ACCESS_CONTROL access;

    status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);
    if (status == OK)
    {
        status = LocateEitSchedSubTable(&access, tid_extensions, mjd_start_day, NORM_EITSC_DATA);

        /* try to lock the current data first */
        if ((status == OK) && ((status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date))== OK))
        {
            /* In NORM format the index of last event of sub_table is events_stored - 1 */
            if (CopyNormContentOut(content_info, (norm_data_header->events_stored - 1),
                max_size, norm_data_header) == OK)
            {
                /* Find the day of the event */
                content_info->content_start_day = start_date;

                for(day_offset = 0; day_offset < 4; day_offset++)
                {
                    if (norm_data_header->day_first_event[day_offset] != EIT_DATA_INVALID)
                    {
                        /* Since NORM data is not NULL, there is atleast one event.
                         * day_offset_of_last_event is assigned atleast once */
                        day_offset_of_last_event = day_offset;
                    }
                }

                /* Update the event start day by adding the number of days from start of sub_table
                 * that has atleast one event per day */
                content_info->content_start_day+=day_offset_of_last_event;
            }
            UnlockEitSubtableData(&access);
        }        
        /* Last sub-table could be in 'inter' format */
        else if((status = LocateEitSchedSubTable(&access, tid_extensions, mjd_start_day, INTER_EITSC_DATA)) == OK)
        {
            status = LockEitSubtableInterData(&access, (void**)&inter_header, &start_date);
            if (status == OK)
            {
                status = GetInterLastEventOfSubtable(&event, inter_header);
                if (status == OK)
                {
                    if (CopyInterContentOut(content_info,
                        event, max_size, inter_header) == OK)
                    {
                        content_info->content_start_day = start_date;
                        content_info->content_start_day += event->start_day;
                    }
                }
                UnlockEitSubtableInterData(&access);
            }
        }
        CloseTable(&access);
    }
    return (status);
}


/******************************************************************************
 *
 *  Function Name : SortDvbContentList
 *  Description   : Sort content list
 *  Returns       : none
 *
 ******************************************************************************/
static void SortDvbContentList(MEMORY_OBJECT *cl_resp_block, 
                               ULONG num_of_contents, 
                               USHORT flags)
{
    CONTENT_RESPONSE *cl_resp = NULL;
    SORT_ORDER sort_order;
    CompareFunction cmp_func = NULL;

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"SortDvbContentList","Entry"));    

    cl_resp = cl_resp_block->ptr;
        
    if(NULL != cl_resp)
    {
        sort_order = GetSortOrder(flags);        
        cmp_func = GetSortCompareFunction(flags);
        
        Sort_contents((void *)cl_resp,
                      num_of_contents,
                      cmp_func,
                      SwapContentsInContentList,
                      sort_order);    
    }  

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"SortDvbContentList","Exit"));        
}

/******************************************************************************
 *
 *  Function Name : GetSortCompareFunction
 *  Description   : Get sorting compare function pointer
 *
 *  Params        : [In] USHORT flags
 *  Returns       : CompareFunction cmp_func
 *
 ******************************************************************************/
static CompareFunction GetSortCompareFunction(USHORT flags)
{
    CompareFunction cmp_func = NULL;

    if(OOB_EI_GL_SORT_BY_AZ == (flags & OOB_EI_GL_SORT_BY_AZ))
    {
        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, 
                          INS_FILE_LINE,
                          "GetSortCompareFunction", 
                          "OOB_EI_GL_SORT_BY_AZ"));    
        
        cmp_func = CompGridContentListName;
    }
    else /* (OOB_EI_GL_SORT_BY_TIME == (flags & OOB_EI_GL_SORT_BY_TIME)) */    
    {
        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, 
                          INS_FILE_LINE,
                          "GetSortCompareFunction", 
                          "OOB_EI_GL_SORT_BY_TIME"));    

        cmp_func = CompGridContentListTime;
    }

    return cmp_func;    
}


/******************************************************************************
 *
 *  Function Name : Sort_contents
 *  Description   : Sort contents
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void Sort_contents(void *p_list,
                          ULONG max_events,
                          CompareFunction cmp_func,
                          SwapFunction swp_func,
                          SORT_ORDER sort)
{
    ULONG i  = 0;
    ULONG j = 0;    
        
    if(ASCENDING == sort)
    {
        for(i = 0; i < max_events; i++)
        {
            for(j = (i + 1); j < max_events; j++)
            {    
                /* CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"Sort_contents","i %u j %u max_events %u",i, j, max_events)); */
                
                if(cmp_func(p_list, i, j) < 0)
                {
                    swp_func(p_list, i, j);
                }
            }
        }
    }
    else
    {
        for(i = 0; i < max_events; i++)
        {
            for(j = (i + 1); j < max_events; j++)
            {
                if(cmp_func(p_list, i, j) > 0)
                {
                    swp_func(p_list, i, j);
                }
            }
        }
    }

    return;
}


/******************************************************************************
 *
 *  Function Name : CompGridContentListName
 *
 *  Description   : Compare contents by name
 *
 *  Returns       : BYTE
 *
 ******************************************************************************/
static BYTE CompGridContentListName(void *p_content_list,
                                    ULONG event_one,
                                    ULONG event_two)
{
    CONTENT_RESPONSE *content_list_ptr = (CONTENT_RESPONSE *)p_content_list;

    return ((BYTE)strcmp((void*)content_list_ptr[event_one].content_name, (void*)content_list_ptr[event_two].content_name));
}


/******************************************************************************
 *
 *  Function Name : CompGridContentListTime
 *
 *  Description   : Compare contents based on time
 *
 *  Returns       : BYTE
 *
 ******************************************************************************/
static BYTE CompGridContentListTime(void *p_content_list,
                                    ULONG event_one,
                                    ULONG event_two)
{
    CONTENT_RESPONSE *content_list_ptr = (CONTENT_RESPONSE *)p_content_list;
    BYTE ret_value = 0;
    NDS_TIME nds_time1;
    NDS_TIME nds_time2;
    TIME_STAMP time_stamp1 = 0;
    TIME_STAMP time_stamp2 = 0;

    GetNDSTimeFromContentInfoTime(&nds_time1, &content_list_ptr[event_one]);
    GetNDSTimeFromContentInfoTime(&nds_time2, &content_list_ptr[event_two]);

    time_stamp1 = ConvertNdsTimeToTimeStamp(&nds_time1);
    time_stamp2 = ConvertNdsTimeToTimeStamp(&nds_time2);

    if(time_stamp1 < time_stamp2)
    {
        ret_value = -1;
    }
    else if(time_stamp1 > time_stamp2)
    {
        ret_value = 1;
    }
    /* else ret_value = 0; */

#ifdef CORE_CONTENT_LIST_DBG_EX2
    CONTENT_LIST_MSG_EX2((CORE_SEVERITY_NONE,INS_FILE_LINE,"CompGridContentListTime",
                          "event_one %u name %s ret_value %d",event_one,content_list_ptr[event_one].content_name,ret_value));

    CONTENT_LIST_MSG_EX2((CORE_SEVERITY_NONE,INS_FILE_LINE,"CompGridContentListTime","event_two %u name %s ret_value %d",
                          event_two,content_list_ptr[event_two].content_name,ret_value));
#endif

    return ret_value;
}


/******************************************************************************
 *
 *  Function Name : SwapContentsInContentList
 *
 *  Description   : Swap contents in content list for the input indexes
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void SwapContentsInContentList(void *p_content_list,
                                      ULONG event_one,
                                      ULONG event_two)
{
    CONTENT_RESPONSE *content_list_ptr = (CONTENT_RESPONSE *)p_content_list;
    CONTENT_RESPONSE temp_grid_list_event;

    CONTENT_LIST_MSG_EX2((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "SwapContentsInContentList",
                      "BEFORE SWAP: EVENT 1: ev_id %u ev_start_time %u ev_name %s event_one %u event_two %u",
                      content_list_ptr[event_one].content_id,
                      content_list_ptr[event_one].content_start_time,
                      content_list_ptr[event_one].content_name,
                      event_one,
                      event_two));
    
    CONTENT_LIST_MSG_EX2((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "SwapContentsInContentList",
                      "BEFORE SWAP: EVENT 2: ev_id %u ev_start_time %u ev_name %s",
                      content_list_ptr[event_two].content_id,
                      content_list_ptr[event_two].content_start_time,
                      content_list_ptr[event_two].content_name));

    memset((void*)&temp_grid_list_event, 
           0, 
           sizeof(CONTENT_RESPONSE));

    memcpy((void*)&temp_grid_list_event,
           (void*)(content_list_ptr + event_two),
           sizeof(CONTENT_RESPONSE));
    
    memcpy((void*)(content_list_ptr + event_two),
           (void*)(content_list_ptr + event_one),
           sizeof(CONTENT_RESPONSE));
    
    memcpy((void*)(content_list_ptr + event_one),
           (void*)&temp_grid_list_event,
           sizeof(CONTENT_RESPONSE));

    CONTENT_LIST_MSG_EX2((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "SwapContentsInContentList",
                      "AFTER SWAP: EVENT 1: ev_id %u ev_start_time %u ev_name %s",
                      content_list_ptr[event_one].content_id,
                      content_list_ptr[event_one].content_start_time,
                      content_list_ptr[event_one].content_name));
    
    CONTENT_LIST_MSG_EX2((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "SwapContentsInContentList",
                      "AFTER SWAP: EVENT 2: ev_id %u ev_start_time %u ev_name %s",
                      content_list_ptr[event_two].content_id,
                      content_list_ptr[event_two].content_start_time,
                      content_list_ptr[event_two].content_name));
    
}
#endif /* ENABLE_CONTENT_LIST_SUPPORT */
