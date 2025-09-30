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
*  Task/Module Name : CAL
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

/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"

/*Intermodule Includes*/
#include "coredbg.h"
#include "database.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"


#ifdef IP_CMDC_SI_CLIENT


typedef STATUS (*CMDC_CONTENT_LIST_RESPONSE_Handlers)(CONTENT_RESPONSE *dest_content_response, 
                                                      const CMDC_API_Object_Handle *object_handle,
                                                      void *tag);


static STATUS ContentServiceReference(CONTENT_RESPONSE *dest_content_response, 
                                      const CMDC_API_Object_Handle *object_handle,
                                      void *tag);

static STATUS ContentId(CONTENT_RESPONSE *dest_content_response, 
                        const CMDC_API_Object_Handle *object_handle,
                        void *tag);
                                                                               
static STATUS ContentDuration(CONTENT_RESPONSE *dest_content_response, 
                              const CMDC_API_Object_Handle *object_handle,
                              void *tag);

static STATUS ContentGenre(CONTENT_RESPONSE *dest_content_response, 
                           const CMDC_API_Object_Handle *object_handle,
                           void *tag);
  
static STATUS  ContentTitle(CONTENT_RESPONSE *dest_content_response, 
                            const CMDC_API_Object_Handle *object_handle,
                            void *tag);

static STATUS ContentParentalRating(CONTENT_RESPONSE *dest_content_response, 
                            const CMDC_API_Object_Handle *object_handle,
                            void *tag);

static STATUS ContentStartDateTime(CONTENT_RESPONSE *dest_content_response, 
                                   const CMDC_API_Object_Handle *object_handle,
                                   void *tag);
#ifdef ENABLE_CONTENT_LIST_SUPPORT

static STATUS GetContentService(CONTENT_RESPONSE *dest_content_response,
                                const CMDC_API_Object_Handle *object_handle);
#endif
static STATUS GetContentTitle(const CMDC_API_Object_Handle *object_handle,
                              SYSTEMSTRING_Handle *title_handle);

static STATUS RetrieveContent(CONTENT_RESPONSE *dest_content_response,
                            const CMDC_API_Object_Handle *object_handle,
                            void *tag);

static STATUS GetContentPropertyObject(CMDC_API_Object_Handle response_handle,
                                       CMDC_API_Object_Handle *object_handle,
                                       ULONG *num_of_contents);

static void GetContentListBuffer(CONTENT_RESPONSE **resp_buffer,
                                 CAL_SESSION *cal_session,
                                 ULONG num_of_contents_in_resp);

static ULONG GetNumberOfRequestedContents(CAL_SESSION *cal_session);

static STATUS ProcessContentListResponse(CAL_SESSION *cal_session, ULONG contents_retrieved);

static MEMORY_OBJECT *GetCListMemBlockFromCalSession(CAL_SESSION *cal_session);


static ULONG RetrieveContentList(CMDC_API_Object_Handle *object_handle,
                                 ULONG num_of_resp_contents,
                                 CAL_SESSION *cal_session);

extern void PostPayloadToCAL(CMDC_API_Notify_Response_t *response, ULONG event);

static ULONG GetContentProperty(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                CMDC_API_Object_Handle *object_handle);

static ULONG GetContentPropertyCount(CAL_CMDC_RESPONSE_OBJECT *current_response);

static void CAL_RESPONSE_ContentList(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                     CAL_SESSION *cal_session);

static CMDC_CONTENT_LIST_RESPONSE_Handlers f_content_list_response[] = { ContentServiceReference,
                                                                         ContentId,
                                                                         ContentDuration,
                                                                         ContentGenre,
                                                                         ContentTitle,
                                                                         ContentParentalRating,
                                                                         ContentStartDateTime,
                                                                         NULL
                                                                       };

    
/****************************************************************************
*
*  Function Name :  ContentServiceReference   
*  Description   :  Extract content service reference
*  Returns       :  Status
*    
*****************************************************************************/
static STATUS ContentServiceReference(CONTENT_RESPONSE *dest_content_response, 
                                      const CMDC_API_Object_Handle *object_handle,
                                      void *tag)
{
    STATUS ret_status = NOT_OK;
#ifdef ENABLE_CONTENT_LIST_SUPPORT
    USHORT clist_session_id = ((CAL_SESSION*)tag)->cal_info_request.info_req.cmdc_req.cl_req_params.cl_session_id;
    
    if(OK == GetContentService(dest_content_response, object_handle))
    {        
        if(TRUE == ValidateCListService(&dest_content_response->service_ref, clist_session_id))
        {
            CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"ContentServiceReference","service_ref 0x%x 0x%x 0x%x",
                                 dest_content_response->service_ref.service_id,
                                 dest_content_response->service_ref.transport_stream_id,
                                 dest_content_response->service_ref.original_network_id));
            
            ret_status = OK;
        }
    }
#endif /* ENABLE_CONTENT_LIST_SUPPORT */
    
    return ret_status;
}

#ifdef ENABLE_CONTENT_LIST_SUPPORT


/****************************************************************************
*
*  Function Name :  GetContentService   
*  Description   :  Extract content service reference
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
static STATUS GetContentService(CONTENT_RESPONSE *dest_content_response,
                                const CMDC_API_Object_Handle *object_handle)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t numResultElems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEMLOCATOR_Handle loc_servref = SYSTEMLOCATOR_NULL_HANDLE;

    cmdc_api_status = CMDC_API_Create_PropertyLocator(*object_handle, 
                                                      CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
                                                      0,
                                                      &numResultElems, 
                                                      &loc_servref);

    if(CMDC_API_STATUS_OK == cmdc_api_status)
    {
        (void)Cal_SystemLocatorGetDvbTriplet(loc_servref, &(dest_content_response->service_ref) );
        Cal_SystemLocatorDestroy(loc_servref);

        ret_status = OK;
    }    

    return ret_status;
}
#endif

/****************************************************************************
*
*  Function Name :  ContentId   
*  Description   :  Extract content id
*  Returns       :  Status
*    
*****************************************************************************/
static STATUS ContentId(CONTENT_RESPONSE *dest_content_response, 
                        const CMDC_API_Object_Handle *object_handle,
                        void *tag)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG content_id = 0;

    tag = tag;

    /* ULive01738771 */
    cmdc_api_status = Get_PropertyInt(*object_handle, 
                                      CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID, 
                                      &content_id);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        dest_content_response->content_id = (USHORT)content_id;
    }

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"ContentId","content_id 0x%x",dest_content_response->content_id));

    return ret_status;
}

                                                                               
/****************************************************************************
*
*  Function Name :  ContentDuration   
*  Description   :  Extract content duration
*  Returns       :  Status
*    
*****************************************************************************/
static STATUS ContentDuration(CONTENT_RESPONSE *dest_content_response, 
                              const CMDC_API_Object_Handle *object_handle,
                              void *tag)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    tag = tag;
    
    cmdc_api_status = Get_PropertyInt(*object_handle, 
                                      CMDC_API_PROPERTY_CONTENT_I_DURATION, 
                                      &dest_content_response->content_duration);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  ContentGenre   
*  Description   :  Extract content genre
*  Returns       :  Status
*    
*****************************************************************************/
static STATUS ContentGenre(CONTENT_RESPONSE *dest_content_response, 
                           const CMDC_API_Object_Handle *object_handle,
                           void *tag)
{
    SYSTEMSTRING_Handle genre_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t numResultElems = 1;

    tag = tag;
    
    cmdc_api_status = CMDC_API_Create_PropertyString(*object_handle, 
                                                     CMDC_API_PROPERTY_CONTENT_S_GENRE, 
                                                     0, 
                                                     &numResultElems, 
                                                     &genre_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        dest_content_response->content_genre = Cal_SystemStringGetEventGenre(genre_handle);
        Cal_SystemStringDestroy(genre_handle);
    }    

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  ContentTitle   
*  Description   :  Extract content title
*  Returns       :  Status
*    
*****************************************************************************/
static STATUS ContentTitle(CONTENT_RESPONSE *dest_content_response, 
                           const CMDC_API_Object_Handle *object_handle,
                           void *tag)
{
    SYSTEMSTRING_Handle title_handle = SYSTEMSTRING_NULL_HANDLE;
    STATUS ret_status = NOT_OK;
    ULONG title_len = 0;

    tag = tag;

    ret_status = GetContentTitle(object_handle, &title_handle);

    if(OK == ret_status)
    {
        ret_status = Cal_SystemStringGetBytesPrefEncoding(title_handle, 
                                                          &dest_content_response->content_name[0], 
                                                          sizeof(dest_content_response->content_name), 
                                                          &title_len);

        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"ContentTitle","title %s",dest_content_response->content_name));

        Cal_SystemStringDestroy(title_handle);
    }    

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  GetContentTitle   
*  Description   :  Extract contentt title
*  Returns       :  Status
*    
*****************************************************************************/
static STATUS GetContentTitle(const CMDC_API_Object_Handle *object_handle,
                              SYSTEMSTRING_Handle *title_handle)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t numResultElems = 1;
    
    cmdc_api_status = CMDC_API_Create_PropertyString(*object_handle, 
                                                     CMDC_API_PROPERTY_CONTENT_S_TITLE, 
                                                     0, 
                                                     &numResultElems, 
                                                     title_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

#if 0
/****************************************************************************
*
*  Function Name :  ContentRating   
*  Description   :  Extract content rating
*  Returns       :  Status
*    
*****************************************************************************/
/*This code is not required as of now. Retaining this for future use*/
static STATUS ContentRating(CONTENT_RESPONSE *dest_content_response, 
                            const CMDC_API_Object_Handle *object_handle,
                            void *tag)
{
    ULONG content_rating = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    tag = tag;

    cmdc_api_status = Get_PropertyInt(*object_handle, 
                                      CMDC_API_PROPERTY_CONTENT_I_STAR_RATING, 
                                      &content_rating);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        dest_content_response->content_rating = (UBYTE)content_rating;
    }

    ret_status = OK;
    
    return ret_status;/* Since rating is not mandatory paramter */
}
#endif


/****************************************************************************
*
*  Function Name :  ContentParentalRating   
*  Description   :  Extract Parental rating
*  Returns       :  OK/NOT_OK
*    
*****************************************************************************/
/*ULive01720135*/
static STATUS ContentParentalRating(CONTENT_RESPONSE *dest_content_response, 
                            const CMDC_API_Object_Handle *object_handle,
                            void *tag)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    CMDC_API_Object_Handle  rating_object_handle = 0; 
        
    tag = tag;

    cmdc_api_status = CMDC_API_Get_PropertyObject(*object_handle, 
                                                CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING, 
                                                0, 
                                                &num_elem, 
                                                &rating_object_handle);
    
    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        GetParentalRating(&rating_object_handle, &dest_content_response->content_rating);
        
        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE, "ContentParentalRating", "rating %u", dest_content_response->content_rating));
    }

    ret_status = OK;
    
    return ret_status;/* Since rating is not mandatory paramter */
}

/****************************************************************************
*
*  Function Name :  ContentStartDateTime   
*  Description   :  Extract content start date time
*  Returns       :  Status
*    
*****************************************************************************/
static STATUS ContentStartDateTime(CONTENT_RESPONSE *dest_content_response, 
                                   const CMDC_API_Object_Handle *object_handle,
                                   void *tag)
{
    SYSTEMTIME_TIMEDATE content_start_date_time = 0;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    NDS_TIME content_start_time = {0};

    tag = tag;
    
    cmdc_api_status = CAL_Get_PropertyTime(*object_handle, 
                                           CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME, 
                                           &content_start_date_time);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        ConvertTimeStampToNdsTime(content_start_date_time, &content_start_time);
        dest_content_response->content_start_day = content_start_time.mjd;
        dest_content_response->content_start_time = content_start_time.mutc;
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  CAL_RESPONSE_ContentList   
*  Description   :  Extract content list response
*  Returns       :  Status
*    
*****************************************************************************/
static void CAL_RESPONSE_ContentList(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                     CAL_SESSION *cal_session)
{
    ULONG num_of_contents = 0;
    ULONG contents_retrieved = 0;
    CMDC_API_Object_Handle object_handle[MAX_CONTENTS_CMDC_SERVER_CAN_RETURN] = {0};

    num_of_contents = GetContentProperty(current_response, object_handle);
    
    if(0 < num_of_contents)
    {
        /* Clear timer */
        (void)TimerClearTimerEx(GetCalTaskSourceId(), cal_session->cal_timer_id);

        contents_retrieved = RetrieveContentList(object_handle, num_of_contents, cal_session);

        ProcessContentListResponse(cal_session, contents_retrieved);
    }
}


/****************************************************************************
*
*  Function Name :  GetContentProperty   
*  Description   :  Get content property
*  Returns       :  ULONG num_of_contents
*    
*****************************************************************************/
static ULONG GetContentProperty(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                CMDC_API_Object_Handle *object_handle)
{
    ULONG num_of_contents = GetContentPropertyCount(current_response);
    
    if(OK != GetContentPropertyObject(current_response->response_handle, 
                                      object_handle, 
                                      &num_of_contents))
    {
        num_of_contents = 0;
    }

    return num_of_contents;
}


/****************************************************************************
*
*  Function Name :  GetContentPropertyCount   
*  Description   :  Get content property count
*  Returns       :  ULONG num_of_contents
*    
*****************************************************************************/
static ULONG GetContentPropertyCount(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    ULONG num_of_contents = 0;

    (void)CMDC_API_Get_PropertyCount(current_response->response_handle, 
                                     CMDC_API_PROPERTY_CONTENT_OBJECT,
                                     (uint32_t*)&num_of_contents);

    if(MAX_CONTENTS_CMDC_SERVER_CAN_RETURN < num_of_contents)
    {
        num_of_contents = MAX_CONTENTS_CMDC_SERVER_CAN_RETURN;
    }
    
    return num_of_contents;
}


/****************************************************************************
*
*  Function Name :  GetContentPropertyObject   
*  Description   :  Get content property object
*  Returns       :  Status
*    
*****************************************************************************/
static STATUS GetContentPropertyObject(CMDC_API_Object_Handle response_handle,
                                       CMDC_API_Object_Handle *object_handle,
                                       ULONG *num_of_contents)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Get_PropertyObject(response_handle, 
                                                  CMDC_API_PROPERTY_CONTENT_OBJECT, 
                                                  0, 
                                                  (uint32_t*)num_of_contents, 
                                                  object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);
    
    if(0 == (*num_of_contents))
    {
        ret_status |= NOT_OK;
    }
    
    return ret_status;
}

/****************************************************************************
*
*  Function Name :  RetrieveContentList   
*  Description   :  Retrieve content list
*  Returns       :  ULONG contents_retrieved
*    
*****************************************************************************/
static ULONG RetrieveContentList(CMDC_API_Object_Handle *object_handle,
                                 ULONG num_of_resp_contents,
                                 CAL_SESSION *cal_session)
{
    CONTENT_RESPONSE *content = NULL;
    ULONG contents_retrieved = 0;
    ULONG obj_indx = 0;
    ULONG max_contents_required = GetNumberOfRequestedContents(cal_session);
    
    GetContentListBuffer(&content, cal_session, num_of_resp_contents);

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveContentList", "max_contents_required %u num_of_resp_contents %u", max_contents_required, num_of_resp_contents));

    while((NULL != content)&&
          (contents_retrieved < max_contents_required)&&
          (obj_indx < num_of_resp_contents))
    {    
        if(OK == RetrieveContent(&content[contents_retrieved], &object_handle[obj_indx], (void*)cal_session))
        {
            contents_retrieved++;
        }

        obj_indx++;
    }

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveContentList", "num_of_contents retrieved %u", contents_retrieved));

    return contents_retrieved;
}


/****************************************************************************
*
*  Function Name :  RetrieveContent   
*  Description   :  Retrieve content, calls chain of functions to retrieve 
*                   different properties of content
*  Returns       :  none
*    
*****************************************************************************/
static STATUS RetrieveContent(CONTENT_RESPONSE *dest_content_response,
                              const CMDC_API_Object_Handle *object_handle,
                              void *tag)
{
    CMDC_CONTENT_LIST_RESPONSE_Handlers *handler = f_content_list_response;
    ULONG indx = 0;
    STATUS ret_status = OK;

    while((NULL != handler[indx])&&(OK == ret_status))
    {
        ret_status = handler[indx](dest_content_response, object_handle, tag);
        indx++;
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  GetContentListBuffer   
*  Description   :  Get buffer
*  Returns       :  ULONG num_of_contents
*    
*****************************************************************************/
static void GetContentListBuffer(CONTENT_RESPONSE **resp_buffer,
                                 CAL_SESSION *cal_session,
                                 ULONG num_of_contents_in_resp)
{
    MEMORY_OBJECT *mem_block = GetCListMemBlockFromCalSession(cal_session);
        
    mem_block->size = (num_of_contents_in_resp * sizeof(CONTENT_RESPONSE));

    if(OK == RequestMemory(mem_block))
    {
        (*resp_buffer) = (CONTENT_RESPONSE*)mem_block->ptr;
    }
}


/****************************************************************************
*
*  Function Name :  GetContentListMemBlockFromCalSession   
*  Description   :  Get content list mem block from cal session
*  Returns       :    MEMORY_OBJECT *
*    
*****************************************************************************/
static MEMORY_OBJECT *GetCListMemBlockFromCalSession(CAL_SESSION *cal_session)
{
    return (&cal_session->cal_info_request.info_req.cmdc_req.cl_req_params.resp_block);
}


/****************************************************************************
*
*  Function Name :  GetNumberOfRequestedContents   
*  Description   :  Get number of requested contents
*  Returns       :  ULONG max_contents_required
*    
*****************************************************************************/
static ULONG GetNumberOfRequestedContents(CAL_SESSION *cal_session)
{
    return (cal_session->cal_info_request.info_req.cmdc_req.cl_req_params.max_contents_required);
}


/******************************************************************************
*
*  Function Name : ProcessContentListResponse
*  Description   : Process contentlist response
*  Returns       : Status
*
******************************************************************************/
static STATUS ProcessContentListResponse(CAL_SESSION *cal_session, ULONG contents_retrieved)
{
    STATUS ret_status = NOT_OK;
#ifdef ENABLE_CONTENT_LIST_SUPPORT    
    CAL_CONTENT_LIST_REQ_PARAMS *cl_request = NULL;

    cl_request = &cal_session->cal_info_request.info_req.cmdc_req.cl_req_params;    

    /* NOTE: cal request id is nothing but content list session id */

    if(0 < contents_retrieved)
    {
        CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessContentListResponse", "Update cal response with content list async session"));
        
        ret_status = UpdateClSessionWithClResponse(cl_request->cl_session_id,
                                                   &cl_request->resp_block,
                                                   contents_retrieved);
    }

/*if the session has already be deleted or if cmdc has not returned anything
release the allocated memory*/
    
    if(ret_status != OK)
    {        
        ContentListMemoryRelease(&cl_request->resp_block);
    }

    /* Do callback 'ContentListHandleCallback()' to bring mediator in action, which would call
       either the next handler registered during bouquet registration or
       will call the aggregator */

    cl_request->callback(cl_request->next_handle_indx, cl_request->cl_session_id);
#endif /* ENABLE_CONTENT_LIST_SUPPORT */

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  CAL_CmdcContentListResponseCb   
*  Description   :  Cmdc callback function for content list
*  Parameters    :  [In] CMDC_API_Notify_Response_t *response
*  Returns       :  none
*    
*****************************************************************************/
void CAL_CmdcContentListResponseCb(CMDC_API_Notify_Response_t *response)
{
    CONTENT_LIST_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_CmdcContentListResponseCb", "CMDC callback for content list request"));

    PostPayloadToCAL(response, CAL_EV_CONTENT_LIST_RESPONSE);
}


/******************************************************************************
 *
 *  Function Name : Cal_PerformContentListRequest
 *  Description   : Handler function called by cal task, on arrival of content
 *                  list response
 *  Returns       : none
 *
 ******************************************************************************/
void ActionCmdcContentListResponse(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_OBJECT response_object = {0};
    CAL_CMDC_RESPONSE_PL *cmdc_response_payload = (CAL_CMDC_RESPONSE_PL*)payload;

    if(OK == RetrieveCMDCResponseHandle(&cal_session, cmdc_response_payload))
    {
        response_object.response_handle = cmdc_response_payload->response_handle;

        CAL_RESPONSE_ContentList(&response_object, cal_session);

        CalSession_free(cal_session, cmdc_response_payload);    
    }
}


/****************************************************************************
*
*  Function Name : ActionCmdcContentListTimeout   
*  Description   : Handles content list request timeout
*  Parameters    : void *payload contains timer id
*  Returns       : none
*    
*****************************************************************************/
void ActionCmdcContentListTimeout(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    EV_PL_TIMER_TIMEOUT *timeout_pld = payload;

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ActionCmdcContentListTimeout","timer_id %u",timeout_pld->TimerId));

    (void)GetCalSessionObjByTimerId(timeout_pld->TimerId, &cal_session);

    if(NULL != cal_session)
    {
        /* Cancel the cmdc request */
        (void)CMDC_API_Cancel_Request(cal_session->cmdc_req_handle);

        /* Handle content list request timeout */
        ProcessContentListResponse(cal_session, 0);

        /* Free cal session and associated cmdc handles */
        CalSession_free(cal_session, NULL);
    }
}
#endif /* IP_CMDC_SI_CLIENT */
