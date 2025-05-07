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
*  Task/Module Name : OIG
*  File Name        : oig_content_list.c
*  Author           : Rohit Ballurgi
*  Originated       : 30/01/2013
*
*  Description      : Contains the implementation of content list query and 
*                     list preperation
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#include "oig_content_list_local.h"    

#ifdef ENABLE_OOB_SUPPORT

static SetClReqParam f_set_cl_req_params[] = {SetSyncFlag,
                                              SetServerType,
                                              SetOigVersion,
                                              SetServerProtocol,
                                              SetOigApi,
                                              SetMaxEvents,
                                              SetFlags,
                                              SetLanguage,
                                              SetBouquetId,
                                              SetFilterContent,
                                              SetLocStartDateTime,
                                              SetLocServiceRef,
                                              SetLocTitleLength,
                                              SetPlocTitle,
                                              NULL};

/****************************************************************************
*
*  Function Name :  OIG_ContentListRequest   
*  Description   : Content list handler, which will get the content list from
*                  OIG
*  Parameters    : [In] USHORT cl_session_id, 
*                  [In] UBYTE next_handle_indx, 
*                  [In] ContentListHandleCb callback
*  Returns       : none
*    
*****************************************************************************/
void OIG_ContentListRequest(USHORT cl_session_id, 
                            UBYTE next_handle_indx, 
                            ContentListHandleCb callback)
{
    OIG_CONTENT_LIST_RESP mem_list[MAX_ITERATIONS] = {{NULL, 0}};
    USHORT num_of_iterations = 0;
    MEMORY_OBJECT resp_obj;
    ULONG num_of_contents = 0;
    
    CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OIG_ContentListRequest", "cl_session_id %u", cl_session_id));
    
    num_of_contents = GetContentListsFromOig(mem_list, cl_session_id, &num_of_iterations);
    
    if(0 < num_of_contents)
    {
        GetConsolidatedContentList(num_of_contents, &resp_obj, mem_list, num_of_iterations);
        
        (void)UpdateClSessionWithClResponse(cl_session_id, &resp_obj, num_of_contents);
    }

    /* ContentListHandleCallback() */
    callback(next_handle_indx, cl_session_id);
}


/****************************************************************************
*
*  Function Name :  GetConsolidatedContentList   
*  Description   : Oig response retrieved in multiple iterations must be 
*                  consolidated.
*  Parameters    : [In] ULONG num_of_contents, 
*                  [Out] MEMORY_OBJECT *mem_obj,
*                  [In] OIG_CONTENT_LIST_RESP *cl_resp_in_iterations
*                  [In] USHORT num_of_iterations
*  Returns       : none
*    
*****************************************************************************/
static void GetConsolidatedContentList(ULONG num_of_contents, 
                                       MEMORY_OBJECT *mem_obj,
                                       OIG_CONTENT_LIST_RESP *cl_resp_in_iterations,
                                       USHORT num_of_iterations)
{   
    if(OK == ContentListMemoryRequest(num_of_contents, mem_obj))
    {
        ConsolidateContentLists((CONTENT_RESPONSE*)mem_obj->ptr,
                                num_of_contents,
                                cl_resp_in_iterations,
                                num_of_iterations);
    }        
}


/****************************************************************************
*
*  Function Name :  ConsolidateContentLists   
*  Description   : Oig response retrieved in multiple iterations must be 
*                  consolidated.
*  Parameters    : [Out] CONTENT_RESPONSE *dest_buff
*                  [In] ULONG num_of_contents
*                  [In] OIG_CONTENT_LIST_RESP *src_buff
*                  [In] USHORT num_of_iterations
*  Returns       : Number of contents copied
*    
*****************************************************************************/
static ULONG ConsolidateContentLists(CONTENT_RESPONSE *dest_buff,
                                     ULONG num_of_contents,
                                     OIG_CONTENT_LIST_RESP *src_buff,
                                     USHORT num_of_iterations)
{
    ULONG dest_indx = 0;
    USHORT iterator = 0;
    USHORT src_indx = 0;
    OIG_SI_ONE_EVENT *oig_si_one_event = NULL;
    
    CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConsolidateContentLists", "num_of_contents %u num_of_iterations %u", num_of_contents, num_of_iterations));
    
    for(iterator = 0; iterator < num_of_iterations; iterator++)
    {
        oig_si_one_event = GetSourcePointer(src_buff[iterator].mem_tag);

        if(NULL != oig_si_one_event)
        {
            for(src_indx = 0;(src_indx < src_buff[iterator].num_of_contents)&&(dest_indx < num_of_contents); src_indx++)
            {            
                CopyContent(&dest_buff[dest_indx], &oig_si_one_event[src_indx]);                
                dest_indx++;
            }
        }
        
        FreeOigMemory(&(src_buff[iterator].mem_tag));
    }
        
    CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConsolidateContentLists", "Number of contents copied %u", dest_indx));
        
    return dest_indx;/* Number of contents copied */
}


/****************************************************************************
*
*  Function Name :  CopyContent   
*  Description   : Copies content details
*  Parameters    : [Out] CONTENT_RESPONSE *dest
*                  [In] const OIG_SI_ONE_EVENT *src
*  Returns       : none
*    
*****************************************************************************/
static void CopyContent(CONTENT_RESPONSE *dest, const OIG_SI_ONE_EVENT *src)
{
    memcpy((void*)&(dest->service_ref), (void*)&src->service_ref, sizeof(SERVICE_REF));
    memcpy((void*)dest->content_name, (void*)src->event_title, sizeof(src->event_title));

    dest->content_start_day = src->start_date_time.mjd;
    dest->content_start_time = src->start_date_time.mutc; /* ULive01719596 */
    dest->content_duration = src->event_duration;
    dest->content_id = src->event_id;
    dest->content_genre = src->event_content;
    dest->content = src->user_nibble;
    dest->content_rating = src->event_rating;

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, 
                         INS_FILE_LINE, 
                         "CopyContent", 
                         "content_name %s content_id %u", 
                         dest->content_name, 
                         dest->content_id));
}


/****************************************************************************
*
*  Function Name :  GetSourcePointer   
*  Description   : Gets the pointer to OIG_SI_ONE_EVENT *oig_si_one_event 
*  Parameters    : [In] MEMORY_TAG event_list_resp_tag
*  Returns       : OIG_SI_ONE_EVENT *oig_si_one_event
*    
*****************************************************************************/
static OIG_SI_ONE_EVENT *GetSourcePointer(MEMORY_TAG event_list_resp_tag)
{
    OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp = NULL;
    OIG_SI_ONE_EVENT *oig_si_one_event = NULL;

    if(OK == CMIMemoryLock(event_list_resp_tag, (void **)&si_get_event_list_resp))
    {
        if(OK != CMIMemoryLock(si_get_event_list_resp->event_list,(void **)&oig_si_one_event))
        {
            CONTENT_LIST_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "GetSourcePointer", "ERROR: Attention"));
        }
    }

    return oig_si_one_event;
}

/****************************************************************************
*
*  Function Name :  GetContentListsFromOig   
*  Description   : Retrieves content list from oig in multiple iterations
*  Parameters    : [Out] OIG_CONTENT_LIST_RESP *mem_list
*                  [In] USHORT cl_session_id
*                  [Out] USHORT *num_of_iterations
*  Returns       : total_contents_retrieved
*    
*****************************************************************************/
static ULONG GetContentListsFromOig(OIG_CONTENT_LIST_RESP *mem_list, 
                                    USHORT cl_session_id,
                                    USHORT *num_of_iterations)
{
    USHORT indx = 0;
    UBYTE contents_retrieved = 0;
    ULONG total_contents_retrieved = 0;
    OIG_CL_REQ_PARAMS req_params;
    
    if(OK == ExtractClReqParamsFromClSession(&(req_params.req), cl_session_id))
    {
        /* Since we are querying oig in iterations, we decide here whether the iteration
           is required */
        while(TRUE == CheckIfOigQueryRequired(indx, &req_params, total_contents_retrieved)) 
        {
            CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetContentListsFromOig", "iteration %u total_contents_retrieved %u", indx, total_contents_retrieved));

            contents_retrieved = 0;
            
            if(0 == (contents_retrieved = SendOIGSIOnDemandContentListRequest(&mem_list[indx].mem_tag,&req_params)))
            {
                CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetContentListsFromOig", "Zero contents retrieved"));

                break;/* Break from the loop */
            }
            
            mem_list[indx].num_of_contents = contents_retrieved;
            
            total_contents_retrieved = (total_contents_retrieved + contents_retrieved);
            GetNextLocParams(&req_params.req, mem_list[indx].mem_tag);
            
            indx++;
        }

        if(0 != contents_retrieved)
        {/* Making sure that we have got some contents from OIG in the last iteration */
            indx--;/* To point last run iteration */

            /* Substract number of contents retrieved in last iteration, from total */
            total_contents_retrieved = total_contents_retrieved - mem_list[indx].num_of_contents;
                
            /* Now discard unwanted events */            
            DiscardUnwantedContentsFromLastIteration(&(mem_list[indx]), &(req_params.req));

            /* Add number of valid contents retrieved in last iteration, to total */
            total_contents_retrieved = total_contents_retrieved + mem_list[indx].num_of_contents;         

            indx++;
        }
    }

    *num_of_iterations = indx;
        
    CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetContentListsFromOig", "num_of_iterations %u total_contents_retrieved %u", (*num_of_iterations), total_contents_retrieved));
        
    return total_contents_retrieved;
}


/****************************************************************************
*
*  Function Name : DiscardUnwantedContentsFromLastIteration   
*  Description   : Discard unwanted contents from last iteration
*  Parameters    : [In/Out] OIG_CONTENT_LIST_RESP *mem_list
*                  [In]     CONTENT_LIST_REQUEST *req)
*  Returns       : none
*    
*****************************************************************************/
static void DiscardUnwantedContentsFromLastIteration(OIG_CONTENT_LIST_RESP *mem_list,
                                                     CONTENT_LIST_REQUEST *req)
{
    USHORT content_indx = 0;
    TIME_STAMP filter_end_time = 0;
    OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp = NULL;
    OIG_SI_ONE_EVENT *oig_si_one_event = NULL;
    TIME_STAMP ev_start_time = 0; /* ULive01719596 */

    filter_end_time = ConvertNdsTimeToTimeStamp(&(req->end_date_time));

    if(OK == GetContentPointer(mem_list->mem_tag, &si_get_event_list_resp, &oig_si_one_event))
    {
        while(content_indx < mem_list->num_of_contents)
        {
            ev_start_time = ConvertNdsTimeToTimeStamp(&(oig_si_one_event[content_indx].start_date_time));
            
            if(ev_start_time > filter_end_time) /* ULive01719596 */
            {/* Unwanted content, break the loop */
                break;
            }

            content_indx++;                
        }

        UnlockPointers(si_get_event_list_resp, mem_list->mem_tag);
    }    

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DiscardUnwantedContentsFromLastIteration", "Number of contents discarded %u", (mem_list->num_of_contents - content_indx)));

    mem_list->num_of_contents = content_indx;/* Number of contents within the limit, and to be considered */
}

/****************************************************************************
*
*  Function Name : UnlockPointers   
*  Description   : Unlock the pointers which are locked
*  Parameters    : [In] OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp
*                  [In] MEMORY_TAG mem_tag
*  Returns       : none
*    
*****************************************************************************/
static void UnlockPointers(OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp,
                           MEMORY_TAG mem_tag)
{
    CMIMemoryUnlock(si_get_event_list_resp->event_list);
    CMIMemoryUnlock(mem_tag);
}

/****************************************************************************
*
*  Function Name : GetContentPointer   
*  Description   : Get content pointer
*  Parameters    : [In]  MEMORY_TAG mem_tag, 
*                    [Out] OIG_SI_GET_EVENT_LIST_RES **si_get_event_list_resp
*                   [Out] OIG_SI_ONE_EVENT **oig_si_one_event)
*  Returns       : status
*    
*****************************************************************************/
static STATUS GetContentPointer(MEMORY_TAG mem_tag, 
                                OIG_SI_GET_EVENT_LIST_RES **si_get_event_list_resp,
                                OIG_SI_ONE_EVENT **oig_si_one_event)
{
    STATUS ret_status = NOT_OK;

    if(OK == CMIMemoryLock(mem_tag, (void **)si_get_event_list_resp))
    {
        if(OK == CMIMemoryLock((*si_get_event_list_resp)->event_list, (void **)oig_si_one_event))
        {
            ret_status = OK;
        }
        else
        {
            CMIMemoryUnlock(mem_tag);
        }        
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name :  CheckIfOigQueryRequired   
*  Description   : Checks if oig query is required
*  Parameters    : [In] USHORT iteration_no, 
*                  [In] OIG_CL_REQ_PARAMS *req_params,
*                  [In] ULONG total_contents_retrieved
*  Returns       : BOOLEAN query_required = FALSE
*    
*****************************************************************************/
static BOOLEAN CheckIfOigQueryRequired(USHORT iteration_no, 
                                       OIG_CL_REQ_PARAMS *req_params,
                                       ULONG total_contents_retrieved)
{
    BOOLEAN query_required = FALSE;
    ULONG max_contents_required = GetMaxContentsRequired(&(req_params->req));

    if((TRUE == IsReqStartTimeLesserThanEndTime(req_params))&&
       (MAX_ITERATIONS > iteration_no)&&
       (total_contents_retrieved < max_contents_required))
    {
        req_params->contents_required = (max_contents_required - total_contents_retrieved);
        query_required = TRUE;
    }

    return query_required;
}

/****************************************************************************
*
*  Function Name : IsReqStartTimeLesserThanEndTime   
*  Description   : Check if request start time is lesser than req end time
*  Parameters    : [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : BOOLEAN
*    
*****************************************************************************/
static BOOLEAN IsReqStartTimeLesserThanEndTime(OIG_CL_REQ_PARAMS *req_params)
{
    BOOLEAN req_start_time_lesser_than_end_time = FALSE;
    TIME_STAMP start_time = ConvertNdsTimeToTimeStamp(&(req_params->req.start_date_time));
    TIME_STAMP end_time = ConvertNdsTimeToTimeStamp(&(req_params->req.end_date_time));

    if(start_time < end_time)
    {
        req_start_time_lesser_than_end_time = TRUE;
    }

    return req_start_time_lesser_than_end_time;
}

/****************************************************************************
*
*  Function Name :  GetNextLocParams   
*  Description   : Get loc params for next iteration, refering response got in
*                  last iteration.
*  Parameters    : [Out] CONTENT_LIST_REQUEST *req,
*                  [In]  MEMORY_TAG event_list_resp_tag
*  Returns       : none
*    
*****************************************************************************/
static void GetNextLocParams(CONTENT_LIST_REQUEST *req,
                             MEMORY_TAG event_list_resp_tag)
{
    OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp = NULL;
    OIG_SI_ONE_EVENT *oig_si_one_event = NULL;
    UBYTE last_event_indx = 0;

    if(OK == CMIMemoryLock(event_list_resp_tag, (void **)&si_get_event_list_resp))
    {
        if(OK == CMIMemoryLock(si_get_event_list_resp->event_list,(void **)&oig_si_one_event))
        {
            last_event_indx = (si_get_event_list_resp->num_events - 1);
            
            GetNextLocStartDateTime(&req->start_date_time, &oig_si_one_event[last_event_indx]);
            GetNextLocServiceRef(&req->loc_service_ref, &oig_si_one_event[last_event_indx]);

            CMIMemoryUnlock(si_get_event_list_resp->event_list);
        }
        
        CMIMemoryUnlock(event_list_resp_tag);
    }    

    /* This has to be reset, in order to avoid inclusion of current event for further iterations */
    req->flags &= ~OOB_EI_GL_INCLUDE_CURRENT;
}

/****************************************************************************
*
*  Function Name :  GetNextLocServiceRef   
*  Description   : Get loc service reference for next iteration, refering response got in
*                  last iteration. 
*  Parameters    : [Out] SERVICE_REF *loc_service_ref
*                  [In]  const OIG_SI_ONE_EVENT *oig_si_one_event
*  Returns       : none
*    
*****************************************************************************/
static void GetNextLocServiceRef(SERVICE_REF *loc_service_ref, const OIG_SI_ONE_EVENT *oig_si_one_event)
{
    memcpy((void*)loc_service_ref, (void*)&(oig_si_one_event->service_ref), sizeof(*loc_service_ref));
}

/****************************************************************************
*
*  Function Name :  GetNextLocStartDateTime   
*  Description   : Get loc start date time for next iteration, refering response got in
*                  last iteration. 
*  Parameters    : [Out] NDS_TIME *loc_start_date_time
*                  [In]  const OIG_SI_ONE_EVENT *oig_si_one_event
*  Returns       : none
*    
*****************************************************************************/
static void GetNextLocStartDateTime(NDS_TIME *loc_start_date_time, const OIG_SI_ONE_EVENT *oig_si_one_event)
{
    memcpy((void*)loc_start_date_time, (void*)&(oig_si_one_event->start_date_time), sizeof(*loc_start_date_time));
}

/****************************************************************************
*
*  Function Name : GetMaxContentsRequired   
*  Description   : Gets maximum conntents required from OIG
*  Parameters    : [In] CONTENT_LIST_REQUEST *req
*  Returns       : ULONG max_contents
*    
*****************************************************************************/
static ULONG GetMaxContentsRequired(CONTENT_LIST_REQUEST *req)
{
    return (req->max_contents - req->num_of_contents_copied);
}

/****************************************************************************
*
*  Function Name : SendOIGSIOnDemandContentListRequest   
*  Description   : Send on demand content list request to oig
*  Parameters    : [Out] MEMORY_TAG *event_list_resp_tag
*                  [In]  OIG_CL_REQ_PARAMS *req_params)
*  Returns       : UBYTE num_contents_retrieved
*    
*****************************************************************************/
static UBYTE SendOIGSIOnDemandContentListRequest(MEMORY_TAG *event_list_resp_tag,
                                                 OIG_CL_REQ_PARAMS *req_params)
{
    OOB_INFO_REQ oob_info_req;
    UBYTE num_contents_retrieved = 0;

    FrameRequest(&oob_info_req, req_params);
        
    if(OK == GetMemoryForOigQuery(event_list_resp_tag, &oob_info_req))
    {
        GetSIRequestIdentifier(&oob_info_req.oob_req_id);

        if(OK == (STATUS)OOB_InfoRequest(&oob_info_req, *event_list_resp_tag))
        {
            num_contents_retrieved = GetNumContentsInResp(*event_list_resp_tag);
        }
    }

    if(0 == num_contents_retrieved)
    {
        FreeOigMemory(event_list_resp_tag);
    }        

    return(num_contents_retrieved);
}

/****************************************************************************
*
*  Function Name : FreeOigMemory   
*  Description   : Free the intermediate memory used to store oig response
*  Parameters    : [In] MEMORY_TAG *event_list_resp_tag
*  Returns       : none
*    
*****************************************************************************/
static void FreeOigMemory(MEMORY_TAG *event_list_resp_tag)
{
    OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp = NULL;

    CMIMemoryLock((*event_list_resp_tag), (void **)&si_get_event_list_resp);

    if(NULL != si_get_event_list_resp)
    {
        CMIMemoryRelease(&si_get_event_list_resp->event_list);
        si_get_event_list_resp->event_list = NULL;
    }

    CMIMemoryUnlock(*event_list_resp_tag);
    CMIMemoryRelease(event_list_resp_tag);
    (*event_list_resp_tag) = NULL;
}

/****************************************************************************
*
*  Function Name : GetMemoryForOigQuery   
*  Description   : Gets the intermediate memory used to store oig response
*  Parameters    : [Out] MEMORY_TAG *event_list_resp_tag
*                   [In]  OOB_INFO_REQ *oob_info_req
*  Returns       : STATUS
*    
*****************************************************************************/
static STATUS GetMemoryForOigQuery(MEMORY_TAG *event_list_resp_tag, OOB_INFO_REQ *oob_info_req)
{
    OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp = NULL;
    ULONG resp_len = 0;
    STATUS ret_status = NOT_OK;
    UBYTE max_events = GetMaxEvents(oob_info_req);
    
    /*Request memory for oob_info_req.resp_tag*/
    resp_len = sizeof(OIG_SI_GET_EVENT_LIST_RES);

    if(OK == CMIMemoryRequest(event_list_resp_tag, NO_DISCARD, resp_len))
    {
        if(OK == CMIMemoryLock(*event_list_resp_tag, (void **)&si_get_event_list_resp))
        {
            if(OK == CMIMemoryRequest(&si_get_event_list_resp->event_list,
                                      NO_DISCARD, max_events * sizeof(OIG_SI_ONE_EVENT)))

            {
                ret_status = OK;
            }

            CMIMemoryUnlock(*event_list_resp_tag);
        }
    }    

    return ret_status;
}

/****************************************************************************
*
*  Function Name : GetMaxEvents   
*  Description   : Gets maximum events expected from OIG
*  Parameters    : [In] const OOB_INFO_REQ *oob_info_req
*  Returns       : UBYTE max_events
*    
*****************************************************************************/
static UBYTE GetMaxEvents(const OOB_INFO_REQ *oob_info_req)
{
    return (oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.max_events);
}

/****************************************************************************
*
*  Function Name : GetPreferredLang   
*  Description   : Gets preferred language
*  Parameters    : [Out] ISO639 *language
*  Returns       : none
*    
*****************************************************************************/
static void GetPreferredLang(ISO639 *language)
{
    language->lang[0] = (UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);
    language->lang[1] = (UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);
    language->lang[2] = (UBYTE) (g_preferred_storage.language & 0x000000FF);
}


/****************************************************************************
*
*  Function Name : SetSyncFlag   
*  Description   : Set sync flag in request
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetSyncFlag(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    req_params = req_params;
    
    oob_info_req->synch = TRUE;
}

/****************************************************************************
*
*  Function Name : SetServerType   
*  Description   : Sets server type
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetServerType(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    req_params = req_params;

    oob_info_req->oob_server_type = OOB_SERVER_TYPE_OIG;
}

/****************************************************************************
*
*  Function Name : SetOigVersion   
*  Description   : Sets OIG version used
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetOigVersion(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    req_params = req_params;
    oob_info_req->info_req.oig_info_req.oig_version = OIG2;
}

/****************************************************************************
*
*  Function Name : SetServerProtocol   
*  Description   : Sets server protocol
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetServerProtocol(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    req_params = req_params;
    oob_info_req->oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;
}

/****************************************************************************
*
*  Function Name : SetOigApi   
*  Description   : Set OIG api
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetOigApi(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    req_params = req_params;
    oob_info_req->info_req.oig_info_req.oig_api = OIG_SI_API_GET_EVENT_LIST;
}

/****************************************************************************
*
*  Function Name : SetMaxEvents   
*  Description   : Sets maximum events expected from OIG
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetMaxEvents(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    UBYTE max_events = MAX_CONTENTS_OIG_CAN_RETURN;
    
    if(MAX_CONTENTS_OIG_CAN_RETURN > req_params->contents_required)
    {
        max_events = (UBYTE)req_params->contents_required;
    }

    oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.max_events = max_events;
}

/****************************************************************************
*
*  Function Name : SetFlags   
*  Description   : Sets flags, used by OIG server for contents filtering
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetFlags(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    USHORT flags = req_params->req.flags;

    flags = flags |0x00f8;

    oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.flags = flags;
}

/****************************************************************************
*
*  Function Name : SetLanguage   
*  Description   : Sets language
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetLanguage(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    req_params = req_params;

    GetPreferredLang(&(oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.language));
}

/****************************************************************************
*
*  Function Name : SetBouquetId   
*  Description   : Sets bouquet id
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetBouquetId(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    req_params = req_params;
    oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.filter_bouquet_id = DBM_GetBouquetId();
}

/****************************************************************************
*
*  Function Name : SetFilterContent   
*  Description   : Sets filter content
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetFilterContent(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.filter_content =  \
        req_params->req.filter_content;
}

/****************************************************************************
*
*  Function Name : SetLocStartDateTime   
*  Description   : Sets locator start date time, used for iterative queries
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetLocStartDateTime(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    memcpy((void*)&oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.loc_start_date_time,
           (void*)&(req_params->req.start_date_time), 
           sizeof(NDS_TIME));    
}

/****************************************************************************
*
*  Function Name : SetLocServiceRef   
*  Description   : Sets locator service reference, used for iterative queries
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetLocServiceRef(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    memcpy(&oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.loc_service_ref,
           &req_params->req.loc_service_ref, 
           sizeof(SERVICE_REF));

}

/****************************************************************************
*
*  Function Name : SetLocTitleLength   
*  Description   : Sets locator title length
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetLocTitleLength(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.loc_title_length =
             (UBYTE)strlen((const char *)req_params->req.loc_title);

}

/****************************************************************************
*
*  Function Name : SetPlocTitle   
*  Description   : Sets locator title
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void SetPlocTitle(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    OIG_SI_GET_EVENT_LIST_REQ *ev_list_req = NULL;

    ev_list_req = &(oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req);
        
    memcpy((void*)ev_list_req->p_loc_title, 
           (void*)req_params->req.loc_title,
           (ev_list_req->loc_title_length+1));
}

/****************************************************************************
*
*  Function Name : FrameRequest   
*  Description   : Frame OIG request for content list query
*  Parameters    : [In] OOB_INFO_REQ *oob_info_req 
*                  [In] OIG_CL_REQ_PARAMS *req_params
*  Returns       : none
*    
*****************************************************************************/
static void FrameRequest(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params)
{
    SetClReqParam *set_req_param = f_set_cl_req_params;
    UBYTE indx = 0;
    
    while(NULL != set_req_param[indx])
    {
        set_req_param[indx](oob_info_req, req_params);
        indx++;
    }
}

/****************************************************************************
*
*  Function Name : GetNumContentsInResp   
*  Description   : Get number of contents in the response
*  Parameters    : [In] MEMORY_TAG resp
*  Returns       : UBYTE num_contents
*    
*****************************************************************************/
static UBYTE GetNumContentsInResp(MEMORY_TAG resp)
{
    OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp = NULL;
    UBYTE num_contents = 0;

    CMIMemoryLock(resp, (void **)&si_get_event_list_resp);

    if(NULL != si_get_event_list_resp)
    {
        num_contents = si_get_event_list_resp->num_events;

        CMIMemoryUnlock(resp);
    }

    return num_contents;
}

#endif /* ENABLE_OOB_SUPPORT */


