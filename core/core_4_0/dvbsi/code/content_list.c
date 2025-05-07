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
*  Task/Module Name : DVB SI
*  File Name        : content_list.c
*  Author           : Rohit Ballurgi
*  Originated       : 09/04/2012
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
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "ca_core.h"
#include "coredbg.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "mem_obj.h"
#include "content_list.h"
#include "oob.h"
#include "cal_sienq.h"

#ifdef ENABLE_CONTENT_LIST_SUPPORT
/* Intramodule includes */
typedef void (*ContentListHandler)(USHORT session_id, UBYTE next_handle_indx, ContentListHandleCb Cb);

/***********************    Static variables    ******************************/

/* Static global array of function pointers. It holds content list handler functions
   registered by different clients, during bouquet registration */
ContentListHandler f_content_list_handler[MAX_CONTENT_LIST_HANDLERS] = {NULL, NULL};

static ASYNC_CL_SESSION f_async_cl_obj_list[MAX_NUM_ASYNC_CL_REQUESTS];

OS_EVENT *f_async_cl_sem;


/********************  Static function declarations   ************************/

static STATUS RequestAsyncClSessionObj(CONTENT_LIST_REQUEST *req,
                                       USHORT *session_id,
                                       GENRE_SCH_GRID_LIST_EX *p_grid_list,
                                       ContentListCb callback);


static CONTENT_LIST_RESPONSE* FindFreeClResponseSlotInClSession(const ASYNC_CL_SESSION *cl_session);

static STATUS RegisterContentListHandler(ContentListHandler handler);

static void RegisterContentListHandlers(void);

static STATUS FetchContentListReqDetails(GENRE_SCH_GRID_LIST_EX *p_grid_list,
                                         ULONG max_events,
                                         USHORT flags,
                                         UBYTE filter_content,
                                         NDS_TIME *start_date_time,
                                         NDS_TIME *end_date_time,
                                         SERVICE_REF *loc_service_ref,
                                         SERVICE_REF *service_list,
                                         ULONG num_of_services,
                                         UBYTE *p_loc_title,
                                         USHORT *request_handle,
                                         ContentListCb callback,
                                         CONTENT_LIST_REQUEST *req);

static void ContentListAggregator(USHORT session_id);

static ULONG GetAggregatedContentList(ASYNC_CL_SESSION *cl_session);

static ULONG MergeTwoSortedContentLists(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                        ULONG app_buffer_size,
                                        INTER_CONTENT_LIST_RESP *inter_resp,
                                        USHORT flags);

static ULONG MergeTwoSortedContentListByNameInAscending(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                                        ULONG app_buffer_size,
                                                        INTER_CONTENT_LIST_RESP *resp);

static ULONG MergeTwoSortedContentListByNameInDescending(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                                         ULONG app_buffer_size,
                                                         INTER_CONTENT_LIST_RESP *resp);

static ULONG MergeTwoSortedContentListByTimeInAscending(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                                        ULONG app_buffer_size,
                                                        INTER_CONTENT_LIST_RESP *resp);

static ULONG MergeTwoSortedContentListByTimeInDescending(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                                         ULONG app_buffer_size,
                                                         INTER_CONTENT_LIST_RESP *resp);

static LONG CompareContentName(void *name1, void *name2);

static BYTE CompareContentTime(USHORT start_day_content_1,
                               ULONG start_time_content_1,
                               USHORT start_day_content_2,
                               ULONG start_time_content_2);

static void CopyContentToAppBuffer(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                   CONTENT_RESPONSE *resp);

static ULONG CopyContentListToAppBuffer(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                        ULONG app_buffer_length,
                                        CONTENT_RESPONSE *resp,
                                        ULONG num_of_contents);

static void GetCListRequestId(USHORT *request_id);


static void ContentListAllMemoryRelease(ASYNC_CL_SESSION *cl_session);

static STATUS ExtractContentListInterResponse(ASYNC_CL_SESSION *clist_session,
                                              INTER_CONTENT_LIST_RESP *inter_resp);

static ULONG ConsolidateInterResp(ASYNC_CL_SESSION *clist_session,
                                  INTER_CONTENT_LIST_RESP *inter_resp);

static void LOCK_ASYNC_CL_Session(void);

static void UNLOCK_ASYNC_CL_Session(void);

static SORT_TYPE GetSortType(USHORT flags);

typedef ULONG (*MergeSort)(GENRE_SCH_GRID_LIST_EX *, ULONG , INTER_CONTENT_LIST_RESP *);

static MergeSort GetMergeSortFn(USHORT flags);

static STATUS ReleaseAsyncClSessionObj(USHORT session_id);

static void SetClSession(CONTENT_LIST_REQUEST *req,
                         USHORT *session_id,
                         GENRE_SCH_GRID_LIST_EX *p_grid_list,
                         ContentListCb callback,
                         ASYNC_CL_SESSION * cl_session);

static void ResetClSession(ASYNC_CL_SESSION * cl_session);

static STATUS CompareServiceRef(const SERVICE_REF *serv_ref1, const SERVICE_REF* serv_ref2);

static ASYNC_CL_SESSION * FindFreeClSession(void);

#ifdef ENABLE_OOB_SUPPORT
static STATUS RegisterOigHandlerForContentList(void);
#else /* !ENABLE_OOB_SUPPORT */
static STATUS RegisterCalHandlerForContentList(void);
static STATUS RegisterDvbHandlerForContentList(void);
#endif /* ENABLE_OOB_SUPPORT */

void ContentListHandleCallback(UBYTE next_handle_indx, USHORT session_id);

/*******************   Function Definitions   ****************************/

/*********************    Session managing functions    **********************/

/******************************************************************************
 *
 *  Function Name : InitAsyncClSessionObj
 *  Description   : Initialises async content list session objects
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
static void InitAsyncClSessionObj(void)
{
    UBYTE indx = 0;

    LOCK_ASYNC_CL_Session();

    for(indx = 0; indx < MAX_NUM_ASYNC_CL_REQUESTS; indx++)
    {
        ResetClSession(&f_async_cl_obj_list[indx]);
    }

    UNLOCK_ASYNC_CL_Session();
}


/******************************************************************************
 *
 *  Function Name : RequestAsyncClSessionObj
 *  Description   : Find content list free session
 *
 *  Params        : none
 *  Returns       : ASYNC_CL_SESSION *
 *
 ******************************************************************************/
static ASYNC_CL_SESSION * FindFreeClSession(void)
{
    ULONG indx;
    ASYNC_CL_SESSION *async_si_session = NULL;

    for(indx = 0; indx < MAX_NUM_ASYNC_CL_REQUESTS; indx++)
    {
        if(FALSE == f_async_cl_obj_list[indx].in_use)
        {
            async_si_session = &f_async_cl_obj_list[indx];
            async_si_session->in_use = TRUE;
            break;
        }
    }

    return async_si_session;
}


/******************************************************************************
 *
 *  Function Name : LOCK_ASYNC_CL_Session
 *  Description   : Pends on semaphore
 *
 *  Params        : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void LOCK_ASYNC_CL_Session(void)
{
    UBYTE err;

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"LOCK_ASYNC_CL_Session","Pending on semaphore"));

    OSSemPend(f_async_cl_sem, 0, &err);
}


/******************************************************************************
 *
 *  Function Name : UNLOCK_ASYNC_CL_Session
 *  Description   : Posts the semaphore
 *
 *  Params        : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void UNLOCK_ASYNC_CL_Session(void)
{
    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,"UNLOCK_ASYNC_CL_Session","Posting the semaphore"));

    OSSemPost(f_async_cl_sem);
}


/******************************************************************************
 *
 *  Function Name : RequestAsyncClSessionObj
 *  Description   : Request for content list session
 *
 *  Params        : [IN] CONTENT_LIST_REQUEST *req,
 *                  [OUT]USHORT *session_id,
 *                  [IN] GENRE_SCH_GRID_LIST_EX *p_grid_list
 *                  [IN] ContentListCb callback)
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS RequestAsyncClSessionObj(CONTENT_LIST_REQUEST *req,
                                       USHORT *session_id,
                                       GENRE_SCH_GRID_LIST_EX *p_grid_list,
                                       ContentListCb callback)
{
    STATUS ret_status = NOT_OK;
    ASYNC_CL_SESSION * cl_session = NULL;

    LOCK_ASYNC_CL_Session();

    cl_session = FindFreeClSession();

    if(NULL != cl_session)
    {
        SetClSession(req, session_id, p_grid_list, callback, cl_session);
        ret_status = OK;
    }

    UNLOCK_ASYNC_CL_Session();

    return ret_status;
}


/****************************************************************************
*
*  Function Name : SetClSession
*  Description   : Set supplied parameters to content list session
*  Params        : [IN] CONTENT_LIST_REQUEST *req,
*                  [OUT]USHORT *session_id,
*                  [IN] GENRE_SCH_GRID_LIST_EX *p_grid_list
*                  [IN] ContentListCb callback)
*                   [IN/OUT] ASYNC_CL_SESSION * cl_session
*  Returns       : none
*
*****************************************************************************/
static void SetClSession(CONTENT_LIST_REQUEST *req,
                         USHORT *session_id,
                         GENRE_SCH_GRID_LIST_EX *p_grid_list,
                         ContentListCb callback,
                         ASYNC_CL_SESSION * cl_session)
{
    /* Get unique number to be termed as session id
       which will uniquely indentify each session */
    GetCListRequestId(&cl_session->session_id);
    *session_id = cl_session->session_id;

    /* Copy request parameter */
    (void)memcpy((void*)&cl_session->request,
                 (void*)req,
                 sizeof(CONTENT_LIST_REQUEST));

    /* Register application callback */
    cl_session->app_callback = callback;

    /* Store application response memory */
    cl_session->p_grid_list = p_grid_list;
}


/****************************************************************************
*
*  Function Name : ResetClSession
*  Description   : Reset content list session parameters
*  Parameters    : [IN] ASYNC_CL_SESSION * cl_session
*  Returns       : none
*
*****************************************************************************/
static void ResetClSession(ASYNC_CL_SESSION * cl_session)
{
    /* Release all temporary memories */
    ContentListAllMemoryRelease(cl_session);

    cl_session->in_use = FALSE;
    cl_session->p_grid_list = NULL;
    cl_session->session_id = 0;

    (void)memset((void*)&cl_session->request,
                 0,
                 sizeof(cl_session->request));

    cl_session->app_callback = NULL;
}


/******************************************************************************
 *
 *  Function Name : ExtractClReqParamsFromClSession
 *  Description   : Releases the content list session
 *
 *  Params        : [IN] USHORT session_id
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ExtractClReqParamsFromClSession(CONTENT_LIST_REQUEST *req,
                                       USHORT cl_session_id)
{
    STATUS ret_status = NOT_OK;
    ASYNC_CL_SESSION *cl_session = NULL;

    LOCK_ASYNC_CL_Session();

    cl_session = GetAsyncClSessionById(cl_session_id);

    if(NULL != cl_session)
    {
        (void)memcpy((void*)req,
                     (void*)&cl_session->request,
                     sizeof(CONTENT_LIST_REQUEST));

        ret_status = OK;
    }

    UNLOCK_ASYNC_CL_Session();

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : RequestAsyncClSessionObj
 *  Description   : Releases the content list session
 *
 *  Params        : [IN] USHORT session_id
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ReleaseAsyncClSessionObj(USHORT session_id)
{
    STATUS ret_status = NOT_OK;
    ASYNC_CL_SESSION *cl_session = NULL;

    LOCK_ASYNC_CL_Session();

    cl_session = GetAsyncClSessionById(session_id);

    if(NULL != cl_session)
    {
        ResetClSession(cl_session);
        ret_status = OK;
    }

    UNLOCK_ASYNC_CL_Session();

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : GetAsyncClSessionById
 *  Description   : Returns the content list session maching session id passed
 *                  as the input paramter
 *
 *  Params        : [IN]  session_id
 *  Returns       : ASYNC_CL_SESSION *
 *
 ******************************************************************************/
ASYNC_CL_SESSION * GetAsyncClSessionById(USHORT session_id)
{
    UBYTE indx = 0;
    ASYNC_CL_SESSION *cl_session = NULL;

    for(indx = 0; indx < MAX_NUM_ASYNC_CL_REQUESTS; indx++)
    {
        if(session_id == f_async_cl_obj_list[indx].session_id)
        {
            cl_session = &f_async_cl_obj_list[indx];
            break;
        }
    }

    return cl_session;
}


/******************************************************************************
 *
 *  Function Name : CreateAsyncClSemaphore
 *  Description   : Creates async semaphore for content list session access
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
void CreateAsyncClSemaphore(void)
{
    f_async_cl_sem = OSSemCreate(1);
}


/******************************************************************************
 *
 *  Function Name : UpdateClSessionWithClResponse
 *  Description   : This will update the content list session with the inter
 *                  response, updated by different clients i,e dbman, cal.
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS UpdateClSessionWithClResponse(USHORT session_id,MEMORY_OBJECT *resp_block,ULONG num_of_contents)
{
    ASYNC_CL_SESSION *clist_session = NULL;
    STATUS ret_status = NOT_OK;
    CONTENT_LIST_RESPONSE* cl_response = NULL;

    LOCK_ASYNC_CL_Session();

    clist_session = GetAsyncClSessionById(session_id);

    if((NULL != clist_session)&&
       (NULL != (cl_response = FindFreeClResponseSlotInClSession(clist_session))))
    {
        cl_response->num_of_contents = num_of_contents;
        CopyMemoryObject(&cl_response->resp_block, resp_block);

        /* Each handler will update this value 'num_of_events_copied' */
        clist_session->request.num_of_contents_copied = clist_session->request.num_of_contents_copied + num_of_contents;

        ret_status= OK;
    }

    UNLOCK_ASYNC_CL_Session();

    CONTENT_LIST_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "UpdateClSessionWithClResponse", "ret_status 0x%x", ret_status));

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : FindFreeClResponseSlotInClSession
 *  Description   : In a content list session, multiple clients(i,e dbman and cal)
 *                  are allowed to update with content list inter response, prior
 *                  to it they have to find a free slot.
 *
 *  Params        : [In] const ASYNC_CL_SESSION *cl_session
 *  Returns       : CONTENT_LIST_RESPONSE*
 *
 ******************************************************************************/
static CONTENT_LIST_RESPONSE* FindFreeClResponseSlotInClSession(const ASYNC_CL_SESSION *cl_session)
{
    UBYTE indx = 0;
    CONTENT_LIST_RESPONSE *cl_response = NULL;

    for(indx = 0; indx < MAX_CONTENT_LIST_HANDLERS; indx++)
    {
        if((0 == cl_session->cl_response[indx].num_of_contents)&&
           (FALSE == cl_session->cl_response[indx].resp_block.lock_status))
        {
            cl_response = (CONTENT_LIST_RESPONSE*)&cl_session->cl_response[indx];
        }
    }

    return cl_response;
}


/*******************************************************************************
 *
 *  Function Name : GetCListRequestId
 *  Description   : This function gets a request id to identify the SI request
 *
 *  Parameters    : Input-  None
 *                  Output- request_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void GetCListRequestId(USHORT *request_id)
{
    static USHORT si_req_identifier = 1;

    /* Request message identifier used to
    track and match request/responses,
    value should be 0 - 32767 */
    if(si_req_identifier > C_LIST_REQ_MAX_IDENTIFIER_VALUE)
    {
        si_req_identifier = 1;
    }
    *request_id = si_req_identifier++;
}


/*******************   End of Session managing functions    *********W**********/


/******************************************************************************
 *
 *  Function Name : InitialiseContentListHandlers
 *  Description   : Initialises the handler list to NULL
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
void InitialiseContentListHandlers(void)
{
    UBYTE indx = 0;

    InitAsyncClSessionObj();

    for(indx = 0; indx < MAX_CONTENT_LIST_HANDLERS; indx++)
    {
        f_content_list_handler[indx] = NULL;
    }

    RegisterContentListHandlers();
}


/******************************************************************************
 *
 *  Function Name : RegisterContentListHandlers
 *  Description   : Registers contentlist handlers
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
static void RegisterContentListHandlers(void)
{
#ifdef ENABLE_OOB_SUPPORT
    /* Register OIG handler for content list(events filtered based on genre) */
    RegisterOigHandlerForContentList();

#else /* !ENABLE_OOB_SUPPORT */

    /* Register CAL handler for content list(events filtered based on genre) */
    RegisterCalHandlerForContentList();

    /* Register DVB handler for content list(events filtered based on genre) */
    RegisterDvbHandlerForContentList();

#endif /* ENABLE_OOB_SUPPORT */
}


#ifdef ENABLE_OOB_SUPPORT
/****************************************************************************
*
*  Function Name :  RegisterOigHandlerForContentList   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
static STATUS RegisterOigHandlerForContentList(void)
{
    STATUS ret_status = OK;

    /* Different clients will be registering their handlers, in the later point, 
       when application requests for a content list
       each handler will be executed individually, to prepare aggregated content list.
       [chain of responsibility design pattern] */

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "RegisterOigHandlerForContentList",
                      "Registering OIG_ContentListRequest as contentlist handler"));

    ret_status = RegisterContentListHandler(OIG_ContentListRequest);

    return ret_status;
}

#else /* !ENABLE_OOB_SUPPORT */

/******************************************************************************
 *
 *  Function Name : RegisterCalHandlerForContentList
 *  Description   : It registers 'Cal_ContentListRequest' as the content list
 *                  handler.
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS RegisterCalHandlerForContentList(void)
{
    STATUS ret_status = OK;

    /* Different clients will be registering their handlers, in the later point, 
       when application requests for a content list
       each handler will be executed individually, to prepare aggregated content list.
       [chain of responsibility design pattern] */

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "RegisterCalHandlerForContentList",
                      "Registering Cal_ContentListRequest as contentlist handler"));

#ifdef IP_CMDC_SI_CLIENT
    ret_status = (RegisterContentListHandler((ContentListHandler)Cal_ContentListRequest));
#endif /* IP_CMDC_SI_CLIENT */

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : RegisterDvbHandlerForContentList
 *  Description   : It registers 'Dvb_ContentListRequest' as the content list
 *                  handler.
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS RegisterDvbHandlerForContentList(void)
{
    /* Different clients will be registering their handlers, in the later point, 
       when application requests for a content list
       each handler will be executed individually, to prepare aggregated content list.
       [chain of responsibility design pattern] */

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "RegisterDvbHandlerForContentList",
                      "Registering Dvb_ContentListRequest as contentlist handler"));

    return RegisterContentListHandler(Dvb_ContentListRequest);
}
#endif /* ENABLE_OOB_SUPPORT */


/******************************************************************************
 *
 *  Function Name : RegisterContentListHandler
 *  Description   : It registers 'handler' as the content list
 *                  handler.
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS RegisterContentListHandler(ContentListHandler handler)
{
    UBYTE indx = 0;
    STATUS ret_status = NOT_OK;

    for(indx = 0; indx < MAX_CONTENT_LIST_HANDLERS; indx++)
    {
        if(NULL == f_content_list_handler[indx])
        {
            f_content_list_handler[indx] = handler;

            ret_status = OK;
            break;
        }
    }

    if(OK != ret_status)
    {
        CONTENT_LIST_MSG((CORE_SEVERITY_CAUTION,
                          INS_FILE_LINE,
                          "RegisterContentListHandler",
                          "ERROR: No free slot found"));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : ContentListHandleCallback
 *  Description   : This is the key function of this design,
 *                  this function is the one which passes the responsibility to
 *                  the next level, i,e whether to call next handler(registered
 *                  during bouquet registration) or to call the aggregator.
 *                  This will be registered as callback function, whenever we execute
 *                  a handler function, each handler function will do this callback
 *                  after its job is done.
 *                  This function performs the job of a mediator,
 *
 *  Params        : [IN] UBYTE                next_handle_indx  next handle index,
 *                  [IN] USHORT session_id    session id
 *  Returns       : none
 *
 ******************************************************************************/
void ContentListHandleCallback(UBYTE next_handle_indx, USHORT session_id)
{
    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "ContentListHandleCallback",
                      "session_id %u next_handle_indx %u",
                      session_id,
                      next_handle_indx));

    if((next_handle_indx >= MAX_CONTENT_LIST_HANDLERS)||
       (NULL == f_content_list_handler[next_handle_indx]))
    {
        /* This condition implies, there are no more registered handlers to
           be executed, hence the responsibility can be passed to the aggregator */
        ContentListAggregator(session_id);
    }
    else
    {
        /* next_handle_indx points to valid handler, Hence
           Pass the responsibilty to the next handler registered */
        /* Pass the next index i,e (next_handle_indx + 1) */

        f_content_list_handler[next_handle_indx]((session_id),
                                                 (next_handle_indx + 1),
                                                 (ContentListHandleCb)ContentListHandleCallback);
    }

    return;
}


/******************************************************************************
 *
 *  Function Name : ContentListAggregator
 *  Description   : Aggregates content list inter responses obtained from
 *                  multiple clients
 *
 *  Params        : [In] USHORT session_id
 *  Returns       : none
 *
 ******************************************************************************/
static void ContentListAggregator(USHORT session_id)
{
    ASYNC_CL_SESSION *cl_session = NULL;
    CONTENT_LIST_REQ_STATUS request_status;
    ULONG max_events_copied = 0;

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ContentListAggregator","session_id %u",session_id));

    /* The reason this has to be protected by a semaphore is,
       application can call APICancelContentListRequest anytime to revoke its
       buffer back, and this function will perform write in application
       buffer */
    LOCK_ASYNC_CL_Session();

    cl_session = GetAsyncClSessionById(session_id);
    if(NULL != cl_session)
    {
        /* Perform aggregation */
        max_events_copied = GetAggregatedContentList(cl_session);

        /* Callback to application */
        request_status.status = OK;
        request_status.max_events = max_events_copied;

        cl_session->app_callback(request_status, (USHORT)session_id);

        CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ContentListAggregator",
                          "Application callback done for the request_handle %u max_events_copied %u",
                          session_id,max_events_copied));
    }

    UNLOCK_ASYNC_CL_Session();

    /* Release async content list session object */
    ReleaseAsyncClSessionObj(session_id);
}


/******************************************************************************
 *
 *  Function Name : GetAggregatedContentList
 *  Description   : Aggregates multiple responses to prepare a consolidated
 *                  content list
 *
 *  Params        :
 *  Returns       : none
 *
 ******************************************************************************/
static ULONG GetAggregatedContentList(ASYNC_CL_SESSION *clist_session)
{
    INTER_CONTENT_LIST_RESP inter_resp = {0};
    ULONG max_contents_copied = 0;

    ExtractContentListInterResponse(clist_session, &inter_resp);

    max_contents_copied = ConsolidateInterResp(clist_session, &inter_resp);

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetAggregatedContentList","max_contents_copied %u",max_contents_copied));

    return max_contents_copied;
}


/****************************************************************************
*
*  Function Name : ConsolidateInterResp
*  Description   : Consolidate the inter responses
*  Parameters    : [In] ASYNC_CL_SESSION *clist_session,
*                  [In] INTER_CONTENT_LIST_RESP *inter_resp
*  Returns       : ULONG total number of contents copied
*
*****************************************************************************/
static ULONG ConsolidateInterResp(ASYNC_CL_SESSION *clist_session,
                                  INTER_CONTENT_LIST_RESP *inter_resp)
{
    GENRE_SCH_GRID_LIST_EX *app_buffer = clist_session->p_grid_list;
    ULONG app_buffer_size = clist_session->request.max_contents;
    ULONG max_contents_copied = 0;

    if((NULL != inter_resp->resp1) && (NULL != inter_resp->resp2))
    {
        max_contents_copied = MergeTwoSortedContentLists(app_buffer,
                                                         app_buffer_size,
                                                         inter_resp,
                                                         clist_session->request.flags);
    }
    else if(NULL != inter_resp->resp1)
    {
        max_contents_copied = CopyContentListToAppBuffer(app_buffer,
                                                         app_buffer_size,
                                                         inter_resp->resp1,
                                                         inter_resp->num_of_contents_resp1);
    }
    else if(NULL != inter_resp->resp2)
    {
        max_contents_copied = CopyContentListToAppBuffer(app_buffer,
                                                         app_buffer_size,
                                                         inter_resp->resp2,
                                                         inter_resp->num_of_contents_resp2);
    }

    return max_contents_copied;
}


/******************************************************************************
 *
 *  Function Name : ExtractContentListInterResponse
 *  Description   : Extract content list inte responses
 *
 *  Params        : [In]  ASYNC_CL_SESSION *clist_session,
 *                  [Out] INTER_CONTENT_LIST_RESP *inter_resp
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ExtractContentListInterResponse(ASYNC_CL_SESSION *clist_session,
                                              INTER_CONTENT_LIST_RESP *inter_resp)
{
    STATUS ret_status = OK;

    inter_resp->resp1 = clist_session->cl_response[0].resp_block.ptr;
    inter_resp->num_of_contents_resp1 = clist_session->cl_response[0].num_of_contents;
    inter_resp->resp2 = clist_session->cl_response[1].resp_block.ptr;
    inter_resp->num_of_contents_resp2 = clist_session->cl_response[1].num_of_contents;

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,INS_FILE_LINE,
                         "ExtractContentListResponse",
                         "num_of_contents_resp1 %u num_of_contents_resp2 %u",
                         inter_resp->num_of_contents_resp1,
                         inter_resp->num_of_contents_resp2));

    return ret_status;
}



/****************************************************************************
*
*  Function Name : GetMergeSortFn
*  Description   : Returns pointer to the different sort functions based on
*                  bits set in the flag, input to the API
*  Parameters    : [In] USHORT flags
*  Returns       : MergeSort function pointer
*
*****************************************************************************/
static MergeSort GetMergeSortFn(USHORT flags)
{
    SORT_ORDER sort_order;
    SORT_TYPE sort_type;
    MergeSort ret_fn = NULL;


    sort_order = GetSortOrder(flags);
    sort_type = GetSortType(flags);

    if(SORT_BY_AZ == sort_type)
    {
        if(ASCENDING == sort_order)
        {
            ret_fn = MergeTwoSortedContentListByNameInAscending;
        }
        else
        {
            ret_fn = MergeTwoSortedContentListByNameInDescending;
        }
    }
    else if(SORT_BY_TIME == sort_type)
    {
        if(ASCENDING == sort_order)
        {
            ret_fn = MergeTwoSortedContentListByTimeInAscending;
        }
        else
        {
            ret_fn = MergeTwoSortedContentListByTimeInDescending;
        }
    }

    return ret_fn;
}


/******************************************************************************
 *
 *  Function Name : MergeTwoSortedContentLists
 *  Description   : Merge two sorted content lists
 *  Params        : [Out] GENRE_SCH_GRID_LIST_EX *app_buffer,
 *                  [In]  ULONG app_buffer_size,
 *                  [In]  INTER_CONTENT_LIST_RESP *inter_resp,
 *                  [In]  USHORT flags
 *
 *  Returns       : ULONG total number of contents copied
 *
 ******************************************************************************/
static ULONG MergeTwoSortedContentLists(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                        ULONG app_buffer_size,
                                        INTER_CONTENT_LIST_RESP *inter_resp,
                                        USHORT flags)
{
    ULONG max_contents_copied = 0;
    MergeSort sort_fn = NULL;

    sort_fn = GetMergeSortFn(flags);

    if(NULL != sort_fn)
    {
        max_contents_copied = sort_fn(app_buffer, app_buffer_size, inter_resp);
    }

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"MergeTwoSortedContentLists","contents copied %u",max_contents_copied));

    return max_contents_copied;
}


/******************************************************************************
 *
 *  Function Name : MergeTwoSortedContentListByNameInAscending
 *  Description   : Merg two sorted content list by name in ascending order
 *  Params        : [Out] GENRE_SCH_GRID_LIST_EX *app_buffer,
 *                  [In]  ULONG app_buffer_size,
 *                  [In]  INTER_CONTENT_LIST_RESP *inter_resp,
 *  Returns       : ULONG total number of contents copied
 *
 ******************************************************************************/
static ULONG MergeTwoSortedContentListByNameInAscending(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                                        ULONG app_buffer_size,
                                                        INTER_CONTENT_LIST_RESP *resp)
{
    ULONG indx_1 = 0;
    ULONG indx_2 = 0;
    ULONG indx_3 = 0;
    ULONG max_contents_copied = 0;
    LONG cmp_value = 0;

    while((indx_3 < app_buffer_size)&&
          (indx_1 < resp->num_of_contents_resp1)&&
          (indx_2 < resp->num_of_contents_resp2))
    {
        if(0 == (cmp_value = CompareContentName(resp->resp1[indx_1].content_name, resp->resp2[indx_2].content_name)))
        {/* Copy both the contents */
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);
            indx_1++;
            indx_3++;
            if(indx_3 < app_buffer_size)
            {
                CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);
                indx_2++;
            }
        }
        else if(0 > cmp_value)
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);
            indx_1++;
        }
        else
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);
            indx_2++;
        }

        indx_3++;
    }

    if((indx_1 < resp->num_of_contents_resp1)&&
       (indx_3 < app_buffer_size))
    {
        while((indx_1 < resp->num_of_contents_resp1)&&
              (indx_3 < app_buffer_size))
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_1]);

            indx_1++;
            indx_3++;
        }
    }
    else if((indx_2 < resp->num_of_contents_resp2)&&
            (indx_3 < app_buffer_size))
    {
        while((indx_2 < resp->num_of_contents_resp2)&&
              (indx_3 < app_buffer_size))
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);

            indx_2++;
            indx_3++;
        }
    }

    max_contents_copied = indx_3;

    return max_contents_copied;
}


/******************************************************************************
 *
 *  Function Name : MergeTwoSortedContentListByNameInDescending
 *  Description   : Merg two sorted content list by name in descending order
 *  Params        : [Out] GENRE_SCH_GRID_LIST_EX *app_buffer,
 *                  [In]  ULONG app_buffer_size,
 *                  [In]  INTER_CONTENT_LIST_RESP *inter_resp,
 *  Returns       : ULONG total number of contents copied
 *
 ******************************************************************************/
static ULONG MergeTwoSortedContentListByNameInDescending(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                                         ULONG app_buffer_size,
                                                         INTER_CONTENT_LIST_RESP *resp)
{
    ULONG indx_1 = 0;
    ULONG indx_2 = 0;
    ULONG indx_3 = 0;
    ULONG max_contents_copied = 0;
    LONG cmp_value = 0;

    while((indx_3 < app_buffer_size)&&
          (indx_1 < resp->num_of_contents_resp1)&&
          (indx_2 < resp->num_of_contents_resp2))
    {
        if(0 == (cmp_value = CompareContentName(resp->resp1[indx_1].content_name, resp->resp2[indx_2].content_name)))
        {/* Copy both the contents */
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);
            indx_1++;
            indx_3++;
            if(indx_3 < app_buffer_size)
            {
                CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);
                indx_2++;
            }
        }
        else if(0 < cmp_value)
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);
            indx_1++;
        }
        else
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);
            indx_2++;
        }

        indx_3++;
    }

    if((indx_1 < resp->num_of_contents_resp1)&&
       (indx_3 < app_buffer_size))
    {
        while((indx_1 < resp->num_of_contents_resp1)&&
              (indx_3 < app_buffer_size))
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_1]);

            indx_1++;
            indx_3++;
        }
    }
    else if((indx_2 < resp->num_of_contents_resp2)&&
            (indx_3 < app_buffer_size))
    {
        while((indx_2 < resp->num_of_contents_resp2)&&
              (indx_3 < app_buffer_size))
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);

            indx_2++;
            indx_3++;
        }
    }

    max_contents_copied = indx_3;

    return max_contents_copied;
}



/******************************************************************************
 *
 *  Function Name : MergeTwoSortedContentListByTimeInAscending
 *  Description   : Merg two sorted content list by time in Ascending order
 *  Params        : [Out] GENRE_SCH_GRID_LIST_EX *app_buffer,
 *                  [In]  ULONG app_buffer_size,
 *                  [In]  INTER_CONTENT_LIST_RESP *inter_resp,
 *  Returns       : ULONG total number of contents copied
 *
 ******************************************************************************/
static ULONG MergeTwoSortedContentListByTimeInAscending(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                                        ULONG app_buffer_size,
                                                        INTER_CONTENT_LIST_RESP *resp)
{
    ULONG indx_1 = 0;
    ULONG indx_2 = 0;
    ULONG indx_3 = 0;
    ULONG max_contents_copied = 0;
    BYTE cmp_value = 0;

    while((indx_3 < app_buffer_size)&&
          (indx_1 < resp->num_of_contents_resp1)&&
          (indx_2 < resp->num_of_contents_resp2))
    {
        if(0 == (cmp_value = CompareContentTime(resp->resp1[indx_1].content_start_day,
                                                resp->resp1[indx_1].content_start_time,
                                                resp->resp2[indx_2].content_start_day,
                                                resp->resp2[indx_2].content_start_time)))
        {/* Copy both the contents */
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);
            indx_1++;
            indx_3++;
            if(indx_3 < app_buffer_size)
            {
                CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);
                indx_2++;
            }
        }
        else if(0 > cmp_value)
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);
            indx_1++;
        }
        else
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);
            indx_2++;
        }

        indx_3++;
    }

    if((indx_1 < resp->num_of_contents_resp1)&&
       (indx_3 < app_buffer_size))
    {
        while((indx_1 < resp->num_of_contents_resp1)&&
              (indx_3 < app_buffer_size))
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);

            indx_1++;
            indx_3++;
        }
    }
    else if((indx_2 < resp->num_of_contents_resp2)&&
            (indx_3 < app_buffer_size))
    {
        while((indx_2 < resp->num_of_contents_resp2)&&
              (indx_3 < app_buffer_size))
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);

            indx_2++;
            indx_3++;
        }
    }

    max_contents_copied = indx_3;

    return max_contents_copied;
}


/******************************************************************************
 *
 *  Function Name : MergeTwoSortedContentListByTimeInDescending
 *  Description   : Merg two sorted content list by time in descending order
 *  Params        : [Out] GENRE_SCH_GRID_LIST_EX *app_buffer,
 *                  [In]  ULONG app_buffer_size,
 *                  [In]  INTER_CONTENT_LIST_RESP *inter_resp,
 *  Returns       : ULONG total number of contents copied
 *
 ******************************************************************************/
static ULONG MergeTwoSortedContentListByTimeInDescending(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                                         ULONG app_buffer_size,
                                                         INTER_CONTENT_LIST_RESP *resp)
{
    ULONG indx_1 = 0;
    ULONG indx_2 = 0;
    ULONG indx_3 = 0;
    ULONG max_contents_copied = 0;
    BYTE cmp_value = 0;

    while((indx_3 < app_buffer_size)&&
          (indx_1 < resp->num_of_contents_resp1)&&
          (indx_2 < resp->num_of_contents_resp2))
    {
        if(0 == (cmp_value = CompareContentTime(resp->resp1[indx_1].content_start_day,
                                                resp->resp1[indx_1].content_start_time,
                                                resp->resp2[indx_2].content_start_day,
                                                resp->resp2[indx_2].content_start_time)))
        {/* Copy both the contents */
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);
            indx_1++;
            indx_3++;
            if(indx_3 < app_buffer_size)
            {
                CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);
                indx_2++;
            }
        }
        else if(0 < cmp_value)
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);
            indx_1++;
        }
        else
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);
            indx_2++;
        }

        indx_3++;
    }

    if((indx_1 < resp->num_of_contents_resp1)&&
       (indx_3 < app_buffer_size))
    {
        while((indx_1 < resp->num_of_contents_resp1)&&
              (indx_3 < app_buffer_size))
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp1[indx_1]);

            indx_1++;
            indx_3++;
        }
    }
    else if((indx_2 < resp->num_of_contents_resp2)&&
            (indx_3 < app_buffer_size))
    {
        while((indx_2 < resp->num_of_contents_resp2)&&
              (indx_3 < app_buffer_size))
        {
            CopyContentToAppBuffer(&app_buffer[indx_3], &resp->resp2[indx_2]);

            indx_2++;
            indx_3++;
        }
    }

    max_contents_copied = indx_3;

    return max_contents_copied;
}


/******************************************************************************
 *
 *  Function Name : CompareContentName
 *  Description   : Compare content name
 *
 *  Params        : [In] void *name1,
 *                  [In] void *name2
 *  Returns       : LONG signed long
 *
 ******************************************************************************/
static LONG CompareContentName(void *name1, void *name2)
{
    return ((LONG)strcmp(name1, name2));
}


/******************************************************************************
 *
 *  Function Name : CompareContentTime
 *  Description   : Compare contents by start time
 *  Params        : [In] USHORT start_day_content_1
 *                  [In] ULONG start_time_content_1
 *                  [In] USHORT start_day_content_2
 *                  [In] ULONG start_time_content_2
 *  Returns       : BYTE signed byte
 *
 ******************************************************************************/
static BYTE CompareContentTime(USHORT start_day_content_1,
                               ULONG start_time_content_1,
                               USHORT start_day_content_2,
                               ULONG start_time_content_2)
{
    BYTE ret_value = 0;
    NDS_TIME time_c1;
    NDS_TIME time_c2;
    TIME_STAMP time_stamp_c1 = 0;
    TIME_STAMP time_stamp_c2 = 0;

    time_c1.mjd = start_day_content_1;
    time_c1.mutc = start_time_content_1;

    time_c2.mjd = start_day_content_2;
    time_c2.mutc = start_time_content_2;

    time_stamp_c1 = ConvertNdsTimeToTimeStamp(&time_c1);
    time_stamp_c2 = ConvertNdsTimeToTimeStamp(&time_c2);

    if(time_stamp_c1 < time_stamp_c2)
    {
        ret_value = -1;
    }
    else if(time_stamp_c1 > time_stamp_c2)
    {
        ret_value = 1;
    }

    return ret_value;
}


/******************************************************************************
 *
 *  Function Name : CopyContentToAppBuffer
 *  Description   : Copy content details to app buffer
 *
 *  Params        : [Out] GENRE_SCH_GRID_LIST_EX *app_buffer,
 *                  [In]  CONTENT_RESPONSE *resp)
 *  Returns       : none
 *
 ******************************************************************************/
static void CopyContentToAppBuffer(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                   CONTENT_RESPONSE *resp)
{
    (void)memcpy((void*)&app_buffer->service_ref,
                 (void*)&resp->service_ref,
                 (sizeof(SERVICE_REF)));

    (void)memcpy((void*)app_buffer->event_name,
                 (void*)&resp->content_name[0],
                 (app_buffer->event_name_length));

    app_buffer->event_start_time = resp->content_start_time;
    app_buffer->event_duration = resp->content_duration;
    app_buffer->event_start_day = resp->content_start_day;
    app_buffer->event_id = resp->content_id;
    app_buffer->event_genre = resp->content_genre;
    app_buffer->event_content = resp->content;
    app_buffer->event_rating = resp->content_rating;

    CONTENT_LIST_MSG_EX2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "CopyContentToAppBuffer",
                          "ev_id %u ev_start_time %u ev_duration %u ev_name %s",
                          app_buffer->event_id,
                          app_buffer->event_start_time,
                          app_buffer->event_duration,
                          app_buffer->event_name));
}


/******************************************************************************
 *
 *  Function Name : CopyContentListToAppBuffer
 *  Description   : Copy content list to app buffer
 *
 *  Params        : [Out] GENRE_SCH_GRID_LIST_EX *app_buffer,
 *                    [In]  ULONG app_buffer_length,
 *                    [In]  CONTENT_RESPONSE *resp,
 *                    [In]  ULONG num_of_contents)
 *  Returns       : ULONG number of contents copied
 *
 ******************************************************************************/
static ULONG CopyContentListToAppBuffer(GENRE_SCH_GRID_LIST_EX *app_buffer,
                                        ULONG app_buffer_length,
                                        CONTENT_RESPONSE *resp,
                                        ULONG num_of_contents)
{
    ULONG indx = 0;

    for(indx = 0; (indx < app_buffer_length) && (indx < num_of_contents); indx++)
    {
        CopyContentToAppBuffer(&app_buffer[indx],&resp[indx]);
    }

    return indx;/* Number of contents copied */
}


/******************************************************************************
 *
 *  Function Name : FetchContentListReqDetails
 *  Description   : Fetch content list request parameters
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS FetchContentListReqDetails(GENRE_SCH_GRID_LIST_EX *p_grid_list,
                                         ULONG max_contents,
                                         USHORT flags,
                                         UBYTE filter_content,
                                         NDS_TIME *start_date_time,
                                         NDS_TIME *end_date_time,
                                         SERVICE_REF *loc_service_ref,
                                         SERVICE_REF *service_list,
                                         ULONG num_of_services,
                                         UBYTE *p_loc_title,
                                         USHORT *request_handle,
                                         ContentListCb callback,
                                         CONTENT_LIST_REQUEST *req)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    if((NULL != p_grid_list)&&
       (0 != max_contents)&&
       (NULL != start_date_time)&&
       (NULL != end_date_time)&&
       (NULL != request_handle)&&
       (NULL != callback))
    {
        req->max_contents = max_contents;
        req->flags = flags;
        req->filter_content = filter_content;

        req->start_date_time.mjd = start_date_time->mjd;
        req->start_date_time.mutc = start_date_time->mutc;
        req->end_date_time.mjd = end_date_time->mjd;
        req->end_date_time.mutc = end_date_time->mutc;

/*
        PrintDateTime(&req->start_date_time);
        PrintDateTime(&req->end_date_time);
*/

        if(NULL != loc_service_ref)
        {
            CopyServiceRefFromSourceToDest(&req->loc_service_ref, loc_service_ref, 1);
        }

        CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "FetchContentListReqDetails",
                          "max_events %u num_of_services %u flags 0x%x filter_content 0x%x",
                          max_contents,
                          num_of_services,
                          flags,
                          filter_content));

        if(0 < num_of_services)
        {
            if(MAX_CONTENT_LIST_SERVICES < num_of_services)
            {
                num_of_services = MAX_CONTENT_LIST_SERVICES;
            }

            req->num_of_services = num_of_services;

            CopyServiceRefFromSourceToDest(req->service_list,
                                           service_list,
                                           num_of_services);

        }

        if(NULL != p_loc_title)
        {
            strcpy((void*)req->loc_title, (void*)p_loc_title);
        }

        ret_status = OK;
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : ContentListMemoryRequest
 *  Description   :
 *
 *  Params        :
 *  Returns       : none
 *
 ******************************************************************************/
STATUS ContentListMemoryRequest(ULONG num_of_contents, MEMORY_OBJECT *mem_block)
{
    STATUS ret_status = NOT_OK;

    if(0 < num_of_contents)
    {
        memset((void*)mem_block, 0, sizeof(*mem_block));
        mem_block->size = (num_of_contents * sizeof(CONTENT_RESPONSE));
        ret_status = RequestMemory(mem_block);
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : ContentListMemoryRelease
 *  Description   : Release content list memory
 *
 *  Params        : [IN]  MEMORY_TAG response_tag
 *  Returns       : none
 *
 ******************************************************************************/
void ContentListMemoryRelease(MEMORY_OBJECT *mem_block)
{
    ReleaseMemory(mem_block);
}


/******************************************************************************
 *
 *  Function Name : ContentListAllMemoryRelease
 *  Description   : Release all content list intemediate buffers
 *
 *  Params        : [In] ASYNC_CL_SESSION *cl_session
 *  Returns       : none
 *
 ******************************************************************************/
static void ContentListAllMemoryRelease(ASYNC_CL_SESSION *cl_session)
{
    UBYTE indx = 0;

    for(indx = 0; indx < MAX_CONTENT_LIST_HANDLERS; indx++)
    {
        if(NULL != cl_session->cl_response[indx].resp_block.ptr)
        {
            ReleaseMemory(&cl_session->cl_response[indx].resp_block);
        }
    }

    memset((void*)cl_session->cl_response, 0, sizeof(cl_session->cl_response));
}


/******************************************************************************
 *
 *  Function Name : IncludeCurrentContent
 *  Description   : Whether to include current event or not
 *
 *  Params        : [In] USHORT flags
 *  Returns       : UBYTE present_following
 *
 ******************************************************************************/
UBYTE IncludeCurrentContent(USHORT flags)
{
    UBYTE present_following = SI_FOLLOWING_EVENT;

    if(OOB_EI_GL_INCLUDE_CURRENT & flags)
    {
        present_following = SI_PRESENT_EVENT;
    }

    return present_following;
}


/******************************************************************************
 *
 *  Function Name : MaskFilterContentLowerNibble
 *  Description   : Masks lower nibble of filter content if
 *                  OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2 bit is set
 *
 *  Params        : [In] USHORT flags, UBYTE filter_content
 *  Returns       : UBYTE filter_content
 *
 ******************************************************************************/
UBYTE MaskFilterContentLowerNibble(USHORT flags, UBYTE filter_content)
{
    if(!(OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2 & flags))
    {
        filter_content &= 0xF0;    /*Since this flag is not set, the filter should happen for higher nibble so masking the lower nibble*/
    }

    return filter_content;
}

/******************************************************************************
 *
 *  Function Name : GetSortOrder
 *  Description   : It will get the sort order to be applied for content listing
 *
 *  Params        : USHORT flags
 *  Returns       : SORT_ORDER ASCENDING
 *                             DESCENDING
 *
 ******************************************************************************/
SORT_ORDER GetSortOrder(USHORT flags)
{
    SORT_ORDER sort_order;

    if((flags & OOB_EI_GL_DIRECTION) == OOB_EI_GL_DIRECTION)
    {
        sort_order = ASCENDING;
    }
    else
    {
        sort_order = DESCENDING;
    }

    CONTENT_LIST_MSG_EX((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                         "GetSortOrder",
                         "%s",
                         ((sort_order == 0)?"ASCENDING":"DESCENDING")));

    return sort_order;
}


/****************************************************************************
*
*  Function Name : GetSortType
*  Description   : Get Sort type
*  Parameters    : [In] USHORT flags
*  Returns       : SORT_TYPE sort_type
*
*****************************************************************************/
static SORT_TYPE GetSortType(USHORT flags)
{
    SORT_TYPE sort_type = SORT_BY_NONE;

    if(OOB_EI_GL_SORT_BY_AZ == (flags & OOB_EI_GL_SORT_BY_AZ))
    {
        sort_type = SORT_BY_AZ;
    }
    else /* (OOB_EI_GL_SORT_BY_TIME == (flags & OOB_EI_GL_SORT_BY_TIME)) */
    {
        sort_type = SORT_BY_TIME;
    }

    return sort_type;
}


/******************************************************************************
 *
 *  Function Name : ValidateCListService
 *  Description   : Validates content list service
 *
 *  Params        : [In] const SERVICE_REF *service_ref,
 *                  [In] USHORT clist_session_id
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN ValidateCListService(const SERVICE_REF *service_ref, USHORT clist_session_id)
{
    BOOLEAN valid = FALSE;
    ASYNC_CL_SESSION *async_si_session = NULL;
    ULONG indx = 0;

    async_si_session = GetAsyncClSessionById(clist_session_id);

    if((NULL != async_si_session)&&
       (0 < async_si_session->request.num_of_services))
    {
        for(indx = 0; indx < async_si_session->request.num_of_services; indx++)
        {
            if(OK == CompareServiceRef(service_ref, &(async_si_session->request.service_list[indx])))
            {
                valid = TRUE;
                break;
            }
        }
    }

    return valid;
}


/****************************************************************************
*
*  Function Name:  CompareServiceRef
*  Description   : Compare two service references
*  Parameters    :
*  Returns       : OK if serv_ref1 and serv_ref2 are equal, else NOT_OK
*
*****************************************************************************/
static STATUS CompareServiceRef(const SERVICE_REF *serv_ref1, const SERVICE_REF* serv_ref2)
{
    STATUS status = NOT_OK;

    if((serv_ref1->original_network_id == serv_ref2->original_network_id) &&
        (serv_ref1->transport_stream_id == serv_ref2->transport_stream_id) &&
        (serv_ref1->service_id == serv_ref2->service_id))
    {
        status = OK;
    }

    return status;
}
#endif /* ENABLE_CONTENT_LIST_SUPPORT */


/******************************************************************************
 *
 *  Function Name : APIContentListRequest
 *  Description   : This api is used to get the content list filtered and sorted
 *                  based on bits set in request flag.
 *
 *  Params        : [OUT] GENRE_SCH_GRID_LIST_EX *p_grid_list - This is a pointer
 *                        to an array of GENRE_SCH_GRID_LIST_EX structures for data
 *                        to be written into, the array should have max_events elements
 *                  [IN]  ULONG max_events - This is the number of events which can be
 *                        written into the p_grid_list structure.
 *                  [IN]  USHORT flags - This is a flags field specifying search and
 *                        sort options and should be a bit-wise OR combination of some flags.
 *                  [IN]  UBYTE filter_content - Filter content nibbles.  If either the higher
 *                        nibble (content_nibble_1) or the lower nibble (content_nibble_2) is
 *                        set to zero they are not filtered for in the search criteria.
 *                  [IN]  NDS_TIME *start_date_time - This is the request start time
 *                  [IN]  NDS_TIME *end_date_time - This is the request end time
 *                  [IN]  SERVICE_REF *loc_service_ref - Service reference start point of the
 *                        sorted list
 *                  [IN]  SERVICE_REF *service_list - List of services
 *                  [IN]  ULONG num_of_services - Number of services in the service list passed
 *                        as an input parameter
 *                  [IN]  UBYTE *p_loc_title - NULL terminated string to search for (only applicable
 *                        to A-Z searches)
 *                  [OUT] USHORT *request_handle - Uniquely identifies the content list request
 *                  [IN]  noneContentListCb callback- Callback function, to be called once the content
 *                        list is ready
 *  Returns       : STATUS - STATUS_ASYNCHRONOUS:CORE is processing the request.
 *                             INVALID_PARAMETER:If any of the parameters provided is incorrect.
 *
 *
 ******************************************************************************/
STATUS APIContentListRequest(GENRE_SCH_GRID_LIST_EX *p_grid_list,
                             ULONG max_events,
                             USHORT flags,
                             UBYTE filter_content,
                             NDS_TIME *start_date_time,
                             NDS_TIME *end_date_time,
                             SERVICE_REF *loc_service_ref,
                             SERVICE_REF *service_list,
                             ULONG num_of_services,
                             UBYTE *p_loc_title,
                             USHORT *request_handle,
                             ContentListCb callback)
{
#ifdef ENABLE_CONTENT_LIST_SUPPORT
    CONTENT_LIST_REQUEST req;
    STATUS ret_status = NOT_OK;

    CONTENT_LIST_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "APIContentListRequest",
                      "Entry"));


    (void)memset((void*)&req, 0, sizeof(req));

    ret_status = FetchContentListReqDetails(p_grid_list,
                                            max_events,
                                            flags,
                                            filter_content,
                                            start_date_time,
                                            end_date_time,
                                            loc_service_ref,
                                            service_list,
                                            num_of_services,
                                            p_loc_title,
                                            request_handle,
                                            callback,
                                            &req);

    if((OK == ret_status) &&
       (OK == RequestAsyncClSessionObj(&req, request_handle, p_grid_list, callback)))
    {
        /* if(NULL != f_content_list_handler[0]) This should never be null */
        /* Calling first handler registered, passing value 1, which is nothing but
           the next handler index, to be used by the callback function being passed */
        f_content_list_handler[0](*request_handle, 1, (ContentListHandleCb)ContentListHandleCallback);
        ret_status = STATUS_ASYNCHRONOUS;
    }

    CONTENT_LIST_MSG((CORE_SEVERITY_WARNING,
                      INS_FILE_LINE,
                      "APIContentListRequest",
                      "ret_status 0x%x request_handle %u",
                      ret_status,
                      ((NULL != request_handle)?(*request_handle):0)));

    return ret_status;
#else
    return ILLEGAL_FEATURE;
#endif /* ENABLE_CONTENT_LIST_SUPPORT */
}


/******************************************************************************
 *
 *  Function Name : APICancelContentListRequest
 *  Description   : To cancel content list request
 *
 *  Params        : [In] USHORT request_handle
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICancelContentListRequest(USHORT request_handle)
{
#ifdef ENABLE_CONTENT_LIST_SUPPORT
    /* Access to application buffer will be protected by
       a semaphore, for this request handle, access to
       application buffer is already in progress, the caller
       of this api will be blocked by the semaphore pend reques,
       till the operation completes */

    return ReleaseAsyncClSessionObj(request_handle);
#else
    return ILLEGAL_FEATURE;
#endif /* ENABLE_CONTENT_LIST_SUPPORT */
}

/******************************************************************************
 *
 *  Function Name : CopyServiceRefFromSourceToDest
 *  Description   : Copy service reference from source to destination
 *
 *  Params        : [IN]  const SERVICE_REF *source_serv_ref   source
 *                  [IN]  ULONG num_of_services                number of services
 *                  [OUT] SERVICE_REF *dest_serv_ref           destination
 *  Returns       : none
 *
 ******************************************************************************/
void CopyServiceRefFromSourceToDest(SERVICE_REF *dest_serv_ref,
                                    const SERVICE_REF *source_serv_ref,
                                    ULONG num_of_services)
{
    (void)memcpy((void*)dest_serv_ref,
                 (void*)source_serv_ref,
                 (num_of_services * sizeof(SERVICE_REF)));
}
    
