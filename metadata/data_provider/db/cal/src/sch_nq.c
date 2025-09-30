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
*  Originated       : 28/6/2011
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
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"

/* Intermodule includes */
#ifdef IP_CMDC_SI_CLIENT
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#endif /* IP_CMDC_SI_CLIENT */
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "coredbg.h"
#include "oob.h"
#include "cal_sienq.h"
#include "nwplbsi.h"
#include "mem_obj.h"
#include "dp_common.h"

/* Intramodule includes */
#include "cmi_cmm.h"
#ifdef ENABLE_EITDB_SUPPORT
#include "eitdb_norm.h"
#endif

#ifdef IP_CMDC_SI_CLIENT
#include "cal_cmdc_common_pb.h"
#include "cal.h"

extern OS_EVENT* g_cal_oob_list_sem;

#define OOB_LIST_SEM_PEND(X)   { CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__, "Pend | OOB Semaphore"));\
                                 OSSemPend(g_cal_oob_list_sem, OS_NO_TIMEOUT, &X);\
                                 if (X != OS_NO_ERR) {CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,__func__,"SEM PEND FAILED"));}}


#define OOB_LIST_SEM_POST()  {(void)OSSemPost(g_cal_oob_list_sem);\
                               CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__, "Post | OOB Semaphore"));}											   
/* Function declarations */
static ULONG FrameGridWindowRequest(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                    const GRID_WINDOW_REQ *grid_req,
                                    CAL_GRID_WINDOW_REQ_PARAMS *req);

static void* GetGridWindowCallbackFunc(BOOLEAN sync);

static void ExtractGridWindowRequestServiceList(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                                GRID_WINDOW_SERV_LIST *cmdc_serv_list);

static STATUS GridWindowCallbackSync(void *ptr);

static STATUS GridWindowCallbackAsync(void *ptr);

static ULONG CopyGridServEvents(EV_START_AND_END_TIME_STAMP *req_time,
                                CAL_GRID_WINDOW_SERV *resp_serv,
                                GRID_SERVICE_INFO *app_serv,
                                NO_EVENTS_IN_REQ_AND_RESP *num_events,
                                GRID_WINDOW_RESP *app_buff,
                                USHORT grid_flag);

static void GetEvStartAndEndTimeStamps(const NDS_TIME *ev_start_time,
                                       ULONG ev_duration,
                                       EV_START_AND_END_TIME_STAMP *req_time);

static void CopyGridEvent(GRID_EVENT_INFO *app_ev,
                          CAL_GRID_WINDOW_EV *resp_ev,
                          GRID_WINDOW_RESP *app_buff,
                          USHORT grid_flag);


static void Debug_CopyGridEvent(GRID_EVENT_INFO *app_ev);

static STATUS CopyGenreSchGridEvent(GENRE_SCH_GRID_EVENT *event_info,CAL_GRID_WINDOW_EV *ev_ptr, UBYTE max_size);

static void PrintGridWindowRequestTime(EV_START_AND_END_TIME_STAMP *req_time);

static void PrintEventStartEndTime(TIME_STAMP ev_start_time_stamp, TIME_STAMP ev_end_time_stamp);

static STATUS DispatchGridWindowRequestSync(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                            const GRID_WINDOW_REQ *grid_req,
                                            CAL_INFO_REQ *req,
                                            GRID_WINDOW_RESP *app_buff);

static STATUS DispatchGridWindowRequestAsync(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                             const GRID_WINDOW_REQ *grid_req,
                                             CAL_INFO_REQ *req,
                                             GRID_WINDOW_RESP *app_buff);

static void ExtractGridWindowReqTime(EV_START_AND_END_TIME_STAMP *req_time,
                                     const GRID_WINDOW_REQ *grid_req);

static void PrintGridWindowReqTime(EV_START_AND_END_TIME_STAMP *req_time);

static ULONG LocateGridWindowService(const GRID_WINDOW_RESP *app_buff, const SERVICE_REF *service_ref);
static void ExtractEitInfo(CAL_EVENT_INFO *evList, GRID_EVENT_INFO *gridRespEv, USHORT info_req_flag, const GRID_WINDOW_RESP *grid_resp);
static void GetEventStartEndTime(CAL_EVENT_INFO *evList, TIME_STAMP *evStartTime, TIME_STAMP *evEndTime);
static void CopyEventSynopsis(CAL_EVENT_INFO *evList,
                                GRID_EVENT_INFO *gridRespEv,
                                USHORT info_req_flag,
                                UBYTE maxSynopsisLen);
static void CopyEventTitle(CAL_EVENT_INFO *evList,
                                GRID_EVENT_INFO *gridRespEv,
                                UBYTE maxTitleLen);

static USHORT GetSiRequestID(CAL_SESSION *cal_session);

inline STATUS DispatchGridWindowRequest(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                        const GRID_WINDOW_REQ *grid_req,
                                        CAL_INFO_REQ *req,
                                        ULONG max_events);


typedef STATUS (*CAL_GRID_WINDOW_REQ)(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                      const GRID_WINDOW_REQ *grid_req,
                                      CAL_INFO_REQ *req,
                                      GRID_WINDOW_RESP *app_buff);

static void CopyGridTitle(CAL_GRID_WINDOW_EV *resp_ev,
                         GRID_EVENT_INFO *app_ev,
                         UBYTE max_title_length);

static void CopyGridSynopsis(CAL_GRID_WINDOW_EV *resp_ev,
                        GRID_EVENT_INFO *app_ev,
                        UBYTE max_synopsis_length,
                        USHORT grid_flag);

CAL_GRID_WINDOW_REQ dispatch_grid_window_req[2] = {DispatchGridWindowRequestAsync,
                                                      DispatchGridWindowRequestSync};

static void CalGetServiceRefByEventRef(DVB_EVENT_REF *event_ref, SERVICE_REF *serv_ref, USHORT *event_id);

static void* CalGetEventDetailsFromOOB(USHORT event_id,const SERVICE_REF *service_ref);

typedef struct cal_oob_event_cache
{
    SERVICE_REF     service_ref;
    USHORT          event_id;
    BOOLEAN         in_use;
    CAL_EVENT_INFO  oob_event;
}CAL_OOB_EVENT_CACHE;

static  CAL_OOB_EVENT_CACHE f_cached_oob_event = {{0}};

/******************************************************************************
 *
 *  Function Name : ExtractGridWindowReqServList
 *
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static void ExtractGridWindowRequestServiceList(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                                GRID_WINDOW_SERV_LIST *cmdc_serv_list)
{
    ULONG indx = 0;
    ULONG serv_copied = 0;

    for(indx = 0; indx < req_serv_list->num_of_services; indx++)
    {
        if(TRUE == req_serv_list->serv_list[indx].oob)
        {
            CopyServiceRefFromSourceToDest(&(cmdc_serv_list->service_ref[indx]),
                                           &(req_serv_list->serv_list[indx].service_ref),
                                           1);

            PRINT_SERVICE_REF(req_serv_list->serv_list[indx].service_ref);

            serv_copied++;
        }
    }

    cmdc_serv_list->num_of_services = serv_copied;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "ExtractGridWindowReqServList",
             "Requesting CMDC server for EIT for %u num of services",
             cmdc_serv_list->num_of_services));
}


/******************************************************************************
 *
 *  Function Name : SendCmdcSiGridWindowRequest
 *
 *  Description   : Send request to cmdc server for grid window events
 *
 *  Params        : [IN] UBYTE synch_flag
 *                : [IN] GRID_WINDOW_REQ *grid_req
 *                : [IN/OUT] GRID_WINDOW_RESP *grid_resp
 *                : [OUT] MEMORY_TAG *grid_window_resp_tag
 *                : [IN] USHORT *si_req_id
 *                : [IN] CAL_GRID_REQ *cal_grid_req
 *                : [IN] UBYTE num_cal_services
 *  Changes       : none
 *  Returns       : STATUS  OK      success
 *                :         NOT_OK  failed
 *
 ******************************************************************************/
STATUS SendCmdcSiGridWindowRequest(UBYTE synch_flag,
                                   const GRID_WINDOW_REQ *grid_req,
                                   GRID_WINDOW_RESP *app_buff,
                                   const USHORT *si_req_id,
                                   const CAL_GRID_WINDOW_SERV_LIST *req_serv_list)
{
    CAL_INFO_REQ cal_info_req;
    STATUS ret_status = NOT_OK;

    ClearCalInfoReq(&cal_info_req);

    /* Set request type, ULive01721935 */
    cal_info_req.req_type = GRID_REQ;
    cal_info_req.synch    = synch_flag;

    cal_info_req.info_req.cmdc_req.grid_window_req.si_session_id = *si_req_id;
    cal_info_req.callback = CAL_CmdcGridWindowResponseCb ;

    /* DispatchGridWindowRequestSync() if Sync
       DispatchGridWindowRequestAsync() if Async */
    ret_status = dispatch_grid_window_req[synch_flag](req_serv_list, grid_req, &cal_info_req, app_buff);

    PRINT_RETURN_STATUS(ret_status);

    return ret_status;
}


/*******************************************************************************
 *  Function Name : DispatchGridWindowRequest
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
inline STATUS DispatchGridWindowRequest(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                        const GRID_WINDOW_REQ *grid_req,
                                        CAL_INFO_REQ *req,
                                        ULONG max_events)
{
    STATUS ret_status = NOT_OK;
    ULONG num_services = 0;
    MEMORY_OBJECT *resp = NULL;

    num_services = FrameGridWindowRequest(req_serv_list,
                                          grid_req,
                                          &req->info_req.cmdc_req.grid_window_req);

/* TODO harish number of services is greater then zero thats why you are here in first place.*/

    if(0 < num_services)
    {
        /* Create grid window memory */
        resp = Cal_CreateGridWindowMemory(num_services, max_events);

        ret_status = CmdcGridWindowRequest(req);

        if((ret_status != OK) && (resp!=NULL))
        {
            Cal_FreeGridWindowMemory(resp->tag);
        }

    }

    return ret_status;
}


/*******************************************************************************
 *  Function Name : DispatchGridWindowRequestAsync
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static STATUS DispatchGridWindowRequestAsync(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                             const GRID_WINDOW_REQ *grid_req,
                                             CAL_INFO_REQ *req,
                                             GRID_WINDOW_RESP *app_buff)
{
    STATUS ret_status = STATUS_ASYNCHRONOUS;

    req->info_req.cmdc_req.grid_window_req.callback = GetGridWindowCallbackFunc(FALSE);
    req->info_req.cmdc_req.grid_window_req.response_callback =SchNormal_response_callback;

    if(OK != DispatchGridWindowRequest(req_serv_list, grid_req, req, app_buff->no_of_events))
    {
        ret_status = NOT_OK;
    }

    return ret_status;
}


/*******************************************************************************
 *  Function Name : DispatchGridWindowRequestSync
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static STATUS DispatchGridWindowRequestSync(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                            const GRID_WINDOW_REQ *grid_req,
                                            CAL_INFO_REQ *req,
                                            GRID_WINDOW_RESP *app_buff)
{
    STATUS ret_status = NOT_OK;

    req->info_req.cmdc_req.grid_window_req.callback = GetGridWindowCallbackFunc(TRUE);
    req->info_req.cmdc_req.grid_window_req.response_callback = SchNormal_response_callback;

    if(OK == DispatchGridWindowRequest(req_serv_list, grid_req, req, app_buff->no_of_events))
    {
        PendOnCalSyncSem(req->cal_req_id);

        ret_status = CopyCmdcGridResp(app_buff, &grid_req->start_date_time, grid_req->window_duration,grid_req->flag);
    }

    return ret_status;
}


/*******************************************************************************
 *  Function Name : PendOnCalSyncSem
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
void PendOnCalSyncSem(CAL_REQ_ID  cal_req_id)
{
    CAL_SESSION *cal_session = NULL;
    UBYTE err = 0;

    if(OK == GetCalSessionObjByReqId(cal_req_id, &cal_session))
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "PendOnCalSyncSem", "Sync pending on sem"));

        OSSemPend(cal_session->cal_session_sem, 0, &err);
    }
}


/*******************************************************************************
 *  Function Name : FrameGridWindowRequest
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static ULONG FrameGridWindowRequest(const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
                                    const GRID_WINDOW_REQ *grid_req,
                                    CAL_GRID_WINDOW_REQ_PARAMS *req)
{
    ExtractGridWindowRequestServiceList(req_serv_list, &req->serv_list);

    ExtractGridWindowReqTime(&req->req_time, grid_req);

    return (req->serv_list.num_of_services);
}


/******************************************************************************
 *
 *  Function Name : ExtractGridWindowReqTime
 *
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static void ExtractGridWindowReqTime(EV_START_AND_END_TIME_STAMP *req_time,
                                     const GRID_WINDOW_REQ *grid_req)
{
    req_time->start_time = ConvertNdsTimeToTimeStamp(&grid_req->start_date_time);;
    req_time->end_time = (req_time->start_time + grid_req->window_duration);

    PrintGridWindowReqTime(req_time);
}


/******************************************************************************
 *
 *  Function Name : PrintGridWindowReqTime
 *
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static void PrintGridWindowReqTime(EV_START_AND_END_TIME_STAMP *req_time)
{
    NDS_TIME nds_time;

    ConvertTimeStampToNdsTime(req_time->start_time, &nds_time);

    /* Print start date time */
    //PrintDateTime(&nds_time);

    ConvertTimeStampToNdsTime(req_time->end_time, &nds_time);

    /* Print end date time */
    //PrintDateTime(&nds_time);
}


/******************************************************************************
 *
 *  Function Name : GetGridWindowCallbackFunc
 *
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static void* GetGridWindowCallbackFunc(BOOLEAN sync)
{
    void *cb = NULL;

    if(TRUE == sync)
    {
        cb = GridWindowCallbackSync;
    }
    else
    {
        cb = GridWindowCallbackAsync;
    }

    return cb;
}


/******************************************************************************
 *
 *  Function Name : GridWindowCallbackSync
 *
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static STATUS GridWindowCallbackSync(void *ptr)
{
    CAL_SESSION *cal_session = (CAL_SESSION *)ptr;
    STATUS ret_status = NOT_OK;

    if(OS_NO_ERR == OSSemPost(cal_session->cal_session_sem))
    {
        ret_status = OK;
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : GridWindowCallbackAsync
 *
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static STATUS GridWindowCallbackAsync(void *ptr)
{
    CAL_SESSION *cal_session = (CAL_SESSION *)ptr;
    USHORT si_session_id;

    si_session_id = GetSiRequestID(cal_session);
    /* If Async Notify application about the response */
    return OK; //Cal_GridWindowCallback(cal_session->cal_status, si_session_id);
}

/******************************************************************************
 *
 *  Function Name : GetSiRequestID
 *
 *  Description   :
 *
 *  Parameters    :
 *  Returns       :
 ******************************************************************************/
static USHORT GetSiRequestID(CAL_SESSION *cal_session)
{
    return cal_session->cal_info_request.info_req.cmdc_req.grid_window_req.si_session_id;
}


/******************************************************************************
 *
 *  Function Name : FreeGridWindowRespMemory
 *
 *  Description   : Frees grid window response memory
 *
 *  Params        : [IN] MEMORY_TAG grid_window_resp_tag   grid response memory
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void FreeGridWindowRespMemory(void *grid_window_resp)
{
     Cal_FreeGridWindowMemory(grid_window_resp);
}

/******************************************************************************
 *
 *  Function Name : PrintGridWindowRequestTime
 *
 *  Description   :
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void PrintGridWindowRequestTime(EV_START_AND_END_TIME_STAMP *req_time)
{
    NDS_TIME start_time = {0};
    NDS_TIME end_time =  {0};

    ConvertTimeStampToNdsTime(req_time->start_time, &start_time);
    ConvertTimeStampToNdsTime(req_time->end_time, &end_time);

    //PrintDateTime(&start_time);
    //PrintDateTime(&end_time);
}

/******************************************************************************
 *
 *  Function Name : CopyCmdcGridResp
 *
 *  Description   : Copies cmdc response for grid window query, from an intermediate
 *                  cal buffer to application buffer, once it returns, its
 *                  the caller's responsibility to release the intermediate grid response
 *                  buffer
 *
 *  Params        : [IN/OUT] GRID_WINDOW_RESP *grid_resp
 *                  [IN]     MEMORY_TAG resp_tag
 *                  [IN]     USHORT info_req_flag
 *                  [IN]     NDS_TIME start_date_time
 *                  [IN]     ULONG window_duration
 *  Changes       : none
 *  Returns       : STATUS  OK      success
 *                          NOT_OK  failure
 *
 ******************************************************************************/
STATUS CopyCmdcGridResp(GRID_WINDOW_RESP *app_buff,
                        const NDS_TIME *start_date_time,
                        ULONG window_duration,
                        USHORT grid_flag)
{
    CAL_GRID_WINDOW_RESP *resp = NULL;
    CAL_GRID_WINDOW_SERV *resp_serv = NULL;
    GRID_SERVICE_INFO *app_serv = NULL;
    ULONG i_resp_serv = 0;
    ULONG i_app_serv = 0;
    EV_START_AND_END_TIME_STAMP req_time = {0};
    NO_EVENTS_IN_REQ_AND_RESP num_events = {0};

    num_events.no_req_events = app_buff->no_of_events;

    /* Window start time and end time */
    GetEvStartAndEndTimeStamps(start_date_time, window_duration, &req_time);
    PrintGridWindowRequestTime(&req_time);

    /* Get grid window response */
    resp = (CAL_GRID_WINDOW_RESP *)GetGridWindowBuffer();

    if((NULL != resp) && (0 < resp->num_services))
    {
        CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyCmdcGridResp","num_services %u",resp->num_services));
        PrintGridResponse(resp);

        /* Service pointers */
        resp_serv = resp->serv_list;
        app_serv = app_buff->grid_resp_serv;

        for(i_resp_serv = 0; i_resp_serv < resp->num_services; i_resp_serv++)
        {
            if(CAL_INVALID_INDEX != (i_app_serv = LocateGridWindowService(app_buff, &resp_serv[i_resp_serv].service_ref)))
            {/* This check is to find the right slot, for each service, in app buffer */

                PRINT_SERVICE_REF(app_serv[i_app_serv].serv_ref);

                num_events.no_resp_events = resp_serv[i_resp_serv].num_of_events;
                app_serv[i_app_serv].no_of_events = CopyGridServEvents(&req_time,
                                                                       &resp_serv[i_resp_serv],
                                                                       &app_serv[i_app_serv],
                                                                       &num_events,
                                                                       app_buff,
                                                                       grid_flag);

                CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyCmdcGridResp","no_of_events %u",app_serv[i_app_serv].no_of_events));
            }
        }
    }

    /* Returning zero always, to ensure SAT flow should work properly */
    return OK;
}



/******************************************************************************
 *
 *  Function Name : LocateGridWindowService
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static ULONG LocateGridWindowService(const GRID_WINDOW_RESP *app_buff, const SERVICE_REF *service_ref)
{
    ULONG serv_indx = 0;
    ULONG ret_indx = CAL_INVALID_INDEX;
    GRID_SERVICE_INFO *app_serv = NULL;

    app_serv = app_buff->grid_resp_serv;

    for(serv_indx = 0; serv_indx < app_buff->num_services; serv_indx++)
    {
        if(TRUE == MatchServiceRef(&app_serv[serv_indx].serv_ref,
                                   service_ref))
        {
            ret_indx = serv_indx;
            break;
        }
    }

    return ret_indx;
}


/******************************************************************************
 *
 *  Function Name : MatchServiceRef
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN MatchServiceRef(const SERVICE_REF *serv1, const SERVICE_REF *serv2)
{
    BOOLEAN match_found = FALSE;

    if((serv1->service_id == serv2->service_id)&&
       (serv1->transport_stream_id == serv2->transport_stream_id)&&
       (serv1->original_network_id == serv2->original_network_id))
    {
        match_found = TRUE;
    }

    return match_found;
}


/******************************************************************************
 *
 *  Function Name : CopyGridServEvents
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static ULONG CopyGridServEvents(EV_START_AND_END_TIME_STAMP *req_time,
                                CAL_GRID_WINDOW_SERV *resp_serv,
                                GRID_SERVICE_INFO *app_serv,
                                NO_EVENTS_IN_REQ_AND_RESP *num_events,
                                GRID_WINDOW_RESP *app_buff,
                                USHORT grid_flag)
{
    CAL_GRID_WINDOW_EV *resp_ev = NULL;
    GRID_EVENT_INFO *app_ev = NULL;
    ULONG events_copied = 0;
    ULONG i_resp_ev = 0;
    ULONG i_app_ev = 0;

    resp_ev = resp_serv->ev_list;
    app_ev = app_serv->p_grid_event;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CopyGridServEvents", "resp_serv_events %u app_serv_events %u", num_events->no_resp_events, num_events->no_req_events));

    while((i_resp_ev < num_events->no_resp_events)&&
          (events_copied < num_events->no_req_events))
    {
        /* Here we copy the event only if it ends before req. end time
           OR it has started before req_end time but ends after that */
        if(TRUE == GridEvBoundaryCheck(req_time,
                                       &resp_ev[i_resp_ev].start_date_time,
                                       resp_ev[i_resp_ev].event_duration))
        {
            CopyGridEvent(&app_ev[i_app_ev], &resp_ev[i_resp_ev], app_buff, grid_flag);

            events_copied ++;
            i_app_ev++;
        }

        i_resp_ev++;
    }

    return events_copied;
}


/******************************************************************************
 *
 *  Function Name : PrintEventStartEndTime
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void PrintEventStartEndTime(TIME_STAMP ev_start_time_stamp,
                                     TIME_STAMP ev_end_time_stamp)
{
    NDS_TIME start_time = {0};
    NDS_TIME end_time = {0};

    ConvertTimeStampToNdsTime(ev_start_time_stamp, &start_time);
    ConvertTimeStampToNdsTime(ev_end_time_stamp, &end_time);

/*
    PrintDateTime(&start_time);
    PrintDateTime(&end_time);
*/
}


/******************************************************************************
 *
 *  Function Name : GridEvBoundaryCheck
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN GridEvBoundaryCheck(EV_START_AND_END_TIME_STAMP *req_time,
                                   NDS_TIME *ev_start_time,
                                   ULONG ev_duration)
{
    BOOLEAN pass = FALSE;
    EV_START_AND_END_TIME_STAMP ev_time;

/*
    PrintDateTime(ev_start_time);
*/
    GetEvStartAndEndTimeStamps(ev_start_time,
                               ev_duration,
                               &ev_time);

    PrintEventStartEndTime(ev_time.start_time,
                           ev_time.end_time);

    if((ev_time.end_time > req_time->start_time)&&
       (ev_time.start_time < req_time->end_time))
    {
        pass = TRUE;
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "GridEvBoundaryCheck", "Boundary Check %s", ((pass == TRUE)?"PASS":"FAIL")));

    return pass;
}


/******************************************************************************
 *
 *  Function Name : GetEvStartAndEndTimeStamps
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void GetEvStartAndEndTimeStamps(const NDS_TIME *ev_start_time,
                                       ULONG ev_duration,
                                       EV_START_AND_END_TIME_STAMP *req_time)
{
    req_time->start_time = ConvertNdsTimeToTimeStamp(ev_start_time);

    req_time->end_time = (req_time->start_time + ev_duration);
}


/******************************************************************************
 *
 *  Function Name : CopyGridEvent
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CopyGridEvent(GRID_EVENT_INFO *app_ev,
                            CAL_GRID_WINDOW_EV *resp_ev,
                            GRID_WINDOW_RESP *app_buff,
                            USHORT grid_flag)
{
    app_ev->event_id = resp_ev->event_id;
    app_ev->start_date_time.mjd = resp_ev->start_date_time.mjd;
    app_ev->start_date_time.mutc = resp_ev->start_date_time.mutc;
    app_ev->event_duration = resp_ev->event_duration;
    app_ev->event_rating = resp_ev->event_rating;
    /* ULive01492085 */
    app_ev->user_nibble = resp_ev->event_genre;
	app_ev->event_content = resp_ev->event_content;
    /*ULive01498849 */
    CopyGridTitle(resp_ev, app_ev, app_buff->max_title_length);

    CopyGridSynopsis(resp_ev, app_ev, app_buff->max_synopsis_length, grid_flag);

    /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
    app_ev->event_crid_info->upid = resp_ev->crid_info.upid;
    app_ev->event_crid_info->upid_exp_date = resp_ev->crid_info.upid_exp_date;
    app_ev->event_crid_info->series_id = resp_ev->crid_info.series_id;
    app_ev->event_crid_info->series_exp_date = resp_ev->crid_info.series_exp_date;

    Debug_CopyGridEvent(app_ev);
}


/******************************************************************************
 *
 *  Function Name : Debug_CopyGridEvent
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void Debug_CopyGridEvent(GRID_EVENT_INFO *app_ev)
{
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Debug_CopyGridEvent",
             "id %u duration %u title %s",
             app_ev->event_id,
             app_ev->event_duration,
             app_ev->event_title));

    //PrintDateTime(&app_ev->start_date_time);
}


/******************************************************************************
 *
 *  Function Name : Cal_GetLongSynopsisFromGridResp
 *  Description   : Used to get the event description from grid response,
 *
 *  Params        :[IN]  const SERVICE_REF *service_ref,
 *                 [IN]  USHORT event_id,
 *                 [IN]  MEMORY_TAG resp_tag,
 *                 [OUT] CAL_GRID_EV *event_info
 *  Changes       : none
 *  Returns       : STATUS OK success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_GetLongSynopsisFromGridResp(const DVB_EVENT_REF *dvb_event_ref,
                                       UBYTE *event_description,
                                       USHORT *max_size)
{
    STATUS ret_status = NOT_OK;
    SERVICE_REF service_ref = {0};
    CAL_GRID_WINDOW_EV *ev_ptr = NULL;

    DvbEventRefToServiceRef(&service_ref, dvb_event_ref);

    PRINT_EVENT_REF(dvb_event_ref);

    ev_ptr = Cal_GetEventDetailsFromGridResp(dvb_event_ref->event_id,
                                             &service_ref);

    if((NULL != ev_ptr)&&
       (0 < ev_ptr->long_synopsis_len))
    {
        (void)memcpy((void*)event_description,
                     (void*)ev_ptr->long_synopsis,
                     ev_ptr->long_synopsis_len);

        ret_status = OK;
    }

    PRINT_RETURN_STATUS(ret_status);

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : Cal_GetEventDetailsFromGridResp
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void* Cal_GetEventDetailsFromGridResp(USHORT event_id,
                                      const SERVICE_REF *service_ref)
{
    CAL_GRID_WINDOW_RESP *resp = NULL;
    ULONG i_serv = 0;
    ULONG i_ev = 0;
    void *ret_ptr = NULL;

    resp = (CAL_GRID_WINDOW_RESP *)GetGridWindowBuffer();

    for(i_serv = 0; ((NULL != resp)&&(i_serv < resp->num_services)); i_serv++)
    {
        if(TRUE == MatchServiceRef(&resp->serv_list[i_serv].service_ref, service_ref))
        {
            for(i_ev = 0; i_ev < resp->serv_list[i_serv].num_of_events; i_ev++)
            {
                if(event_id == resp->serv_list[i_serv].ev_list[i_ev].event_id)
                {
                    ret_ptr = &resp->serv_list[i_serv].ev_list[i_ev];
                    break;
                }
            }

            break;
        }
    }

    return ret_ptr;
}



/******************************************************************************
 *
 *  Function Name : CalGetEventDetailsFromOOB
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void* CalGetEventDetailsFromOOB(USHORT event_id,
                                      const SERVICE_REF *service_ref)
{
    void    *ret_ptr    = NULL;
    STATUS  status      = ERROR;
    UBYTE   err         = OS_TIMEOUT;

    OOB_LIST_SEM_PEND(err);
    if (OS_NO_ERR == err)
    {
        /* Check if the event is present in one event cache */
        if((f_cached_oob_event.in_use == TRUE)  &&
           (TRUE == MatchServiceRef(&f_cached_oob_event.service_ref, service_ref)) &&
           (event_id == f_cached_oob_event.event_id))
        {
            /* HIT return cache pointer */
            ret_ptr = &f_cached_oob_event.oob_event;
        }
        else    /* MISS */
        {
            /* Prepare cache */
            if((f_cached_oob_event.in_use == TRUE) &&
                (f_cached_oob_event.oob_event.synopsis_mem_block.ptr != NULL))
            {
                ReleaseMemory(&f_cached_oob_event.oob_event.synopsis_mem_block);
                memset(&f_cached_oob_event,0,sizeof(CAL_OOB_EVENT_CACHE));
            }

            /* Update cache */
            f_cached_oob_event.oob_event.synopsis_mem_block.size = MAX_SYNOPSIS_LEN;
            status = RequestMemory(&f_cached_oob_event.oob_event.synopsis_mem_block);
            if(status == OK)
            {
                status = Cal_GetOOBEventInfo(&f_cached_oob_event.oob_event, service_ref,event_id);
                if(status == OK)
                {
                    f_cached_oob_event.in_use = TRUE;

                    f_cached_oob_event.event_id = event_id;
                    memcpy(&f_cached_oob_event.service_ref,service_ref,sizeof(SERVICE_REF));

                    ret_ptr = &f_cached_oob_event.oob_event;
                }
                else
                {
                    f_cached_oob_event.in_use = FALSE;
                    ReleaseMemory(&f_cached_oob_event.oob_event.synopsis_mem_block);
                }
            }
        }

        OOB_LIST_SEM_POST();
    }

    return ret_ptr;
}

/******************************************************************************
 *
 *  Function Name : DvbEventRefToServiceRef
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void DvbEventRefToServiceRef(SERVICE_REF *service_ref,
                             const DVB_EVENT_REF *event_ref)
{
    service_ref->service_id = event_ref->service_id;
    service_ref->transport_stream_id = event_ref->transport_stream_id;
    service_ref->original_network_id = event_ref->original_network_id;
}



/******************************************************************************
 *
 *  Function Name : Cal_SIGridInfoRequest
 *  Description   : Grid info request for one service
 *
 *  Params        : [IN/OUT] GENRE_SCH_GRID_EVENT *p_grid_event
 *                  [IN]     UBYTE max_size
 *                  [IN/OUT] UBYTE *num_events_in_response
 *                  [IN]     SERVICE_REF *service_reference
 *                  [IN]     BOOLEAN present_following
 *                  [IN]     BOOLEAN oob
 *  Changes       : none
 *  Returns       : STATUS OK      success
 *                         NOT_OK  failure
 *
 ******************************************************************************/
STATUS Cal_SIGridInfoRequest(GENRE_SCH_GRID_EVENT *p_grid_event,
                             UBYTE max_size,
                             UBYTE *num_events_in_response,
                             const SERVICE_REF *service_reference,
                             UBYTE present_following)

{
    ULONG num_of_events_cached = 0;
    CAL_EVENT_INFO *eit_service_events = NULL;
    STATUS ret_status = NOT_OK;
    LONG following_event_index = -1;
    LONG event_index_to_copy = -1;
    LONG present_event_index = -1;
    UBYTE event_indx = 0;
    NDS_TIME request_time;/* initialize */
    NDS_TIME event_time;
    TIME_STAMP request_timestamp = 0;
    TIME_STAMP event_end_time_stamp = 0;
    TIME_STAMP event_start_time_stamp = 0;
    UBYTE event_name_length = 0;
    UBYTE useable_name_length = 0;
    UBYTE events_copied = 0;
    UBYTE err = OS_TIMEOUT;
    /* Need to remove lint from this function */

    request_time.mjd = p_grid_event->event_start_day;
    request_time.mutc = p_grid_event->event_start_time;
    request_timestamp = ConvertNdsTimeToTimeStamp(&request_time);

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

     if (OS_NO_ERR == err)
     {
        eit_service_events = (CAL_EVENT_INFO*)GetInbandEitService(service_reference, &num_of_events_cached);

        if(NULL != eit_service_events)
        {
            /* ulive01143450-CLONE of 1119147:[PTM] CLONE of 118918: Event info is not
            displayed in synopsis area on EPG Home screen */
            while((events_copied < *num_events_in_response) && (event_indx < num_of_events_cached))
            {
                event_time.mjd = eit_service_events[event_indx].event_start_day;
                event_time.mutc = eit_service_events[event_indx].event_start_time;

                event_start_time_stamp = ConvertNdsTimeToTimeStamp(&event_time);

                (void)AddSecondsToNdsTime(&event_time, (LONG) eit_service_events[event_indx].event_duration);

                event_end_time_stamp = ConvertNdsTimeToTimeStamp(&event_time);

                /* Copy the event only if the event starts on or after the request date and time
                    or if the event has already started but not yet ended i.e current event
                    or day cross - over event i.e if event starts at the of previous day and
                    ends the next day */

                if((event_start_time_stamp <= request_timestamp) &&
                (event_end_time_stamp > request_timestamp))
                {
                    present_event_index = event_indx;

                    if((event_indx + 1) < num_of_events_cached)
                    {
                        following_event_index = (event_indx + 1);
                    }

                    if(SI_PRESENT_EVENT == present_following)
                    {
                        event_index_to_copy = present_event_index;
                    }
                    else if(SI_FOLLOWING_EVENT == present_following)
                    {
                        event_index_to_copy = following_event_index;
                        /* Incrementing event_indx as it should not consider this event(following) in
                        the next iteration */
                        event_indx++;
                    }
                }
                else if(event_start_time_stamp >= request_timestamp)
                {
                    event_index_to_copy = event_indx;
                }

                if(event_index_to_copy != -1)
                {
                    ret_status = OK;

                    p_grid_event->event_id = eit_service_events[event_index_to_copy].event_id;
                    p_grid_event->event_start_day = eit_service_events[event_index_to_copy].event_start_day;
                    p_grid_event->event_start_time = eit_service_events[event_index_to_copy].event_start_time;
                    p_grid_event->event_duration = eit_service_events[event_index_to_copy].event_duration;
                    p_grid_event->event_rating = eit_service_events[event_index_to_copy].event_rating;
                    p_grid_event->event_genre = eit_service_events[event_index_to_copy].event_genre;
                    p_grid_event->event_content = eit_service_events[event_index_to_copy].event_content;

                    event_name_length = (UBYTE)eit_service_events[event_index_to_copy].event_title_length;

                    if((p_grid_event->event_name != NULL) && (max_size > 0))
                    {
                        if(event_name_length > 0)
                        {
                            if(event_name_length >= max_size)
                               {
                                useable_name_length = max_size - 1;
                               }
                               else
                               {
                                   useable_name_length = event_name_length;
                               }

                           (void)memcpy(p_grid_event->event_name,
                                        eit_service_events[event_index_to_copy].event_name,
                                        useable_name_length);

                            p_grid_event->event_name[useable_name_length] = STRING_TERMINATOR;
                        }
                        else
                        {
                            p_grid_event->event_name[0] = STRING_TERMINATOR;
                        }
                    }
                    events_copied++;
                    p_grid_event++;
                    event_index_to_copy = -1;
                }
                event_indx++;

            }
        }

        *num_events_in_response = events_copied;

        EVENT_LIST_SEM_POST();
     }
    return ret_status;
}


#ifdef CORE_CMDC_DBG_L2
/******************************************************************************
 *
 *  Function Name : CalDebugPrintCalServGridResp
 *  Description   : This function is meant for debug purposes, it will print
 *                  out entire grid response
 *
 *  Params        : [IN] GRID_EVENT_INFO *resp_ev
 *                  [IN] UBYTE num_events
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CalDebugPrintCalServGridResp(GRID_EVENT_INFO *resp_ev, UBYTE num_events)
{
    UBYTE event_indx = 0;

    while(event_indx < num_events)
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "CalDebugPrintCalServGridResp",
                    "start_time h/m/s %u/%u/%u duration %u event_id %u event_name %s",
               (UBYTE)(resp_ev[event_indx].start_date_time.mutc / 3600),
               (UBYTE)((resp_ev[event_indx].start_date_time.mutc % 3600) / 60),
               (UBYTE)(resp_ev[event_indx].start_date_time.mutc % 60),
               resp_ev[event_indx].event_duration,
               resp_ev[event_indx].event_id,
               resp_ev[event_indx].event_title));

        event_indx++;
    }

}
#endif /* CORE_CMDC_DBG_L2 */


/******************************************************************************
 *
 *  Function Name : Cal_GetEventInfoByEventId
 *
 *  Description   : Gets event details
 *
 *  Params        : [IN]  const DVB_EVENT_REF *dvb_event_ref
 *                  [OUT] GENRE_SCH_GRID_EVENT *event_info
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
STATUS Cal_GetEventInfoByEventId(const DVB_EVENT_REF *dvb_event_ref,
                                 GENRE_SCH_GRID_EVENT *event_info, UBYTE max_size)
{
    STATUS ret_status = NOT_OK;
    ULONG num_of_events = 0;
    CAL_EVENT_INFO *eit_service_ptr = NULL;
    CAL_EVENT_INFO *event_ptr = NULL;
    SERVICE_REF service_ref = {0};
    UBYTE err = OS_TIMEOUT;
    UBYTE event_title_length =0;

    if((dvb_event_ref != NULL) && (event_info != NULL))
    {
        service_ref.service_id = dvb_event_ref->service_id;
        service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
        service_ref.original_network_id = dvb_event_ref->original_network_id;

        /*ULive01728230 */
        EVENT_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            eit_service_ptr = GetInbandEitService(&service_ref, &num_of_events);

            if(NULL != eit_service_ptr)
            {
                event_ptr = CAL_GetEventByEventId((CAL_EVENT_INFO*)eit_service_ptr, dvb_event_ref->event_id, num_of_events);

                if(NULL != event_ptr)
                {
                    /* Event found in inband-cache */
                    event_info->event_start_day = event_ptr->event_start_day;
                    event_info->event_start_time = event_ptr->event_start_time;
                    event_info->event_duration = event_ptr->event_duration;
                    event_info->event_id = event_ptr->event_id;
                    event_info->event_genre = event_ptr->event_genre;
                    event_info->event_content = event_ptr->event_content;
                    event_info->event_rating = event_ptr->event_rating;

                    if(event_info->event_name != NULL)
                    {
                        event_title_length = (max_size < event_ptr->event_title_length)? max_size:event_ptr->event_title_length;
                        (void)memcpy((void*)event_info->event_name,
                                                 (void*)&event_ptr->event_name[0],
                                                 event_ptr->event_title_length);
                    }
                    else
                    {
                        CAL_MSG((CORE_SEVERITY_HIGH_REPORT,
                                 INS_FILE_LINE,
                                 "Cal_GetEventInfoByEventId",
                                 "event_info->event_name is NULL"));
                    }


                    ret_status = OK;
                }
                /*else
                {
                CAL_MSG((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                         "Cal_GetEventInfoByEventId",
                         "event %u not found in inband-cache, querying out of band",
                         dvb_event_ref->event_id));

                ret_status = SendCmdcSiEventInfoRequest(dvb_event_ref, event_info);
                }*/
            }
            else
            {
                CAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "Cal_GetEventInfoByEventId",
                     "ERROR: service not found event_ref 0x%x 0x%x 0x%x 0x%x",
                     dvb_event_ref->event_id,
                     dvb_event_ref->service_id,
                     dvb_event_ref->transport_stream_id,
                     dvb_event_ref->original_network_id));
            }
            EVENT_LIST_SEM_POST();
        }

    }

    return ret_status;
}

#ifdef ENABLE_EITDB_SUPPORT
/******************************************************************************
 *
 *  Function Name : CAL_GetEITDBAllEventsAscending
 *
 *  Description   : Fetches events for a service from CAL cache in ascending order
 *					of time
 *
 *  Params        : [IN]  serv_ref => Service for which events need to be fetched
 *                  [IN] start_index => Start index for the final result list
 *                  [IN] req_num_results => Required number of results
 *					[IN-OUT] event_id_list => List of event ids found for the service
 *					[IN-OUT] total_num_results => This holds the total number of results
 *  Changes       : none
 *  Returns       : number of events for the service
 *
 ******************************************************************************/
ULONG CAL_GetEITDBAllEventsAscending(SERVICE_REF *serv_ref,ULONG start_index,ULONG req_num_results,
                                     USHORT *event_id_list,ULONG *total_num_results)
{
    CAL_EVENT_INFO *event_list = NULL;
    ULONG num_of_events = 0;
    ULONG event_idx = 0;
    ULONG events_found = 0;
    UBYTE err = OS_TIMEOUT;

    EITDB_FUNC_ENTRY();

    EVENT_LIST_SEM_PEND(err);

    if(err == OS_NO_ERR)
    {
        event_list = GetInbandEitService(serv_ref,&num_of_events);
        if((event_list)&&(num_of_events))
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service found in CAL cache. Number of events: %u",
                                                                     num_of_events));
            (*total_num_results) += num_of_events;
            if((start_index < *total_num_results) && (req_num_results > 0))
            {
                /*If the start index falls in between the events of a service, then the event fetching has
                  to start from between*/
                if(start_index >= (*total_num_results - num_of_events))
                {
                    event_idx = start_index - (*total_num_results - num_of_events);
                }
                /*Copy the event ids to the aggregated event list*/
                for(;(event_idx < num_of_events) && (req_num_results > 0);event_idx++)
                {
                    *event_id_list++ = event_list[event_idx].event_id;
                    req_num_results--;
                    events_found++;
                }
            }
        }
        else
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service not found in CAL cache Or Number of events is %u",
                                                         num_of_events));
        }
        EVENT_LIST_SEM_POST();
    }
    EITDB_FUNC_EXIT(OK);
    return events_found;
}

/******************************************************************************
 *
 *  Function Name : CAL_GetEITDBAllEventsDescending
 *
 *  Description   : Fetches events for a service from CAL cache in descending order
 *					of time
 *
 *  Params        : [IN] serv_ref => Service for which events need to be fetched
 *                  [IN] start_index => Start index for the final result list
 *                  [IN] req_num_results => Required number of results
 *					[IN-OUT] event_id_list => List of event ids found for the service
 *					[IN-OUT] total_num_results => This holds the total number of results
 *  Changes       : none
 *  Returns       : number of events for the service
 *
 ******************************************************************************/
ULONG CAL_GetEITDBAllEventsDescending(SERVICE_REF *serv_ref,ULONG start_index,ULONG req_num_results,
                                      USHORT *event_id_list,ULONG *total_num_results)
{
    CAL_EVENT_INFO *event_list = NULL;
    ULONG num_of_events = 0;
    ULONG num_of_events_found = 0;
    ULONG event_idx = 0;
    UBYTE err = OS_TIMEOUT;

    EITDB_FUNC_ENTRY();

    EVENT_LIST_SEM_PEND(err);

    if(err == OS_NO_ERR)
    {
        event_list = GetInbandEitService(serv_ref,&num_of_events);
        if((event_list)&&(num_of_events))
        {
            (*total_num_results) += num_of_events;
            if((start_index < *total_num_results) && (req_num_results > 0))
            {
                /*If the start index falls in between the events of a service, then the event fetching has
                  to start from between*/
                if(start_index >= (*total_num_results - num_of_events))
                {
                    event_idx = *total_num_results - start_index;
                }
                else
                {
                    event_idx = num_of_events;
                }

                num_of_events_found = event_idx;
                /*Copy the event ids to the aggregated event list*/
                for(;(event_idx != 0)&&(req_num_results > 0);event_idx--)
                {
                    *event_id_list++ = event_list[event_idx - 1].event_id;
                    req_num_results--;
                }
                num_of_events_found -= event_idx;
            }
        }
        EVENT_LIST_SEM_POST();
    }

    EITDB_FUNC_EXIT(OK);
    return num_of_events_found;
}

/******************************************************************************
 *
 *  Function Name : CAL_GetEventIdByOffset
 *
 *  Description   : Fetches the event id of a service indicated by the offset
 *
 *  Params        : [IN] serv_ref => Service in which event need to be searched
 *                  [IN] event_offset_idx => Offset of the event in the service
 *                  [OUT] event_id => event id of the found event
 *  Changes       : none
 *  Returns       : OK => Success else NOT_OK
 *
 ******************************************************************************/
STATUS CAL_GetEventIdByOffset(SERVICE_REF *serv_ref,USHORT event_offset_idx,USHORT *event_id)
{
    CAL_EVENT_INFO *event_list = NULL;
    ULONG num_of_events = 0;
    STATUS status = NOT_OK;

    EITDB_FUNC_ENTRY();

    event_list = GetInbandEitService(serv_ref,&num_of_events);
    if((event_list != NULL)&&(num_of_events))
    {
        if(event_offset_idx < num_of_events)
        {
            *event_id = event_list[event_offset_idx].event_id;
            status = OK;
        }
    }

    EITDB_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : CAL_GetEITDBInBandEvent
 *  Description   : This function will retrieve event id and event offset in norm/inter
 *                  for a single event and write it into grid_event structure from the
 *                  STB schedule cache
 *
 *  Parameters    : [in]*service_reference =>service to enquire about
 *                : [in]present_following => include the present event in the response or not
 *                : [in]*request_start_time => start time to search and event from
 *                : [in]first_event => TRUE if first event of search else FALSE
 *                : [out]event_duration => duration of the found event
 *                : [out]*event_id => event id of the found event
 *                : [out]*event_offset_index => event offset of the found event
 *
 *  Changes       :
 *  Returns       : OK if event found else event not found
 *
 ******************************************************************************/

STATUS CAL_GetEITDBInBandEvent(SERVICE_REF *service_ref,UBYTE present_following,
                                 NDS_TIME *request_start_time,BOOLEAN first_event,
                                 ULONG *event_duration,USHORT *event_id,USHORT *event_offset_index)
{
    STATUS status = NOT_OK;
    CAL_EVENT_INFO *event_list = NULL;
    ULONG num_of_events = 0;
    ULONG last_event_idx = 0;
    ULONG event_idx;
    BOOLEAN event_can_be_found = FALSE;
    BOOLEAN event_found = FALSE;
    TIME_STAMP req_start_time;
    TIME_STAMP event_start_time;
    TIME_STAMP first_event_start_time;
    TIME_STAMP last_event_start_time;
    TIME_STAMP last_event_end_time;
    NDS_TIME evt_time;

    EITDB_FUNC_ENTRY();

    event_list = GetInbandEitService(service_ref,&num_of_events);
    if((event_list != NULL)&&(num_of_events))
    {
        last_event_idx = num_of_events - 1;
        if(first_event == TRUE)
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Service ref<%hu,%hu,%hu>. Total number of events: %d",
                        service_ref->original_network_id,
                        service_ref->transport_stream_id,
                        service_ref->service_id,num_of_events));

            req_start_time = ConvertNdsTimeToTimeStamp(request_start_time);

            /*Calculate last event end time*/
            evt_time.mjd = event_list[last_event_idx].event_start_day;
            evt_time.mutc = event_list[last_event_idx].event_start_time;
            last_event_start_time = ConvertNdsTimeToTimeStamp(&evt_time);
            last_event_end_time = last_event_start_time + event_list[last_event_idx].event_duration;

            /*Calculate first event start time*/
            evt_time.mjd = event_list[0].event_start_day;
            evt_time.mutc = event_list[0].event_start_time;
            first_event_start_time = ConvertNdsTimeToTimeStamp(&evt_time);

            if(present_following == SI_PRESENT_EVENT)
            {
                if((req_start_time >= first_event_start_time) && (req_start_time <= last_event_end_time))
                {
                    event_can_be_found = TRUE;
                }
            }
            else if(req_start_time < last_event_start_time)
            {
                event_can_be_found = TRUE;
            }

            if(event_can_be_found == TRUE)
            {
                for(event_idx = 0;event_idx < num_of_events;event_idx++)
                {
                    evt_time.mjd = event_list[event_idx].event_start_day;
                    evt_time.mutc = event_list[event_idx].event_start_time;
                    event_start_time = ConvertNdsTimeToTimeStamp(&evt_time);

                    if(present_following == SI_PRESENT_EVENT)
                    {
                        if((req_start_time >= event_start_time)&&
                           (req_start_time < (event_start_time + event_list[event_idx].event_duration)))
                        {
                            event_found = TRUE;
                            break;
                        }
                    }
                    else if(req_start_time < event_start_time)
                    {
                        event_found = TRUE;
                        break;
                    }
                }
            }
        }
        else
        {
            if(*event_offset_index < last_event_idx)
            {
                event_idx = *event_offset_index + 1;
                event_found = TRUE;
            }
        }

        if(event_found == TRUE)
        {
            *event_offset_index = event_idx;
            request_start_time->mjd = event_list[event_idx].event_start_day;
            request_start_time->mutc = event_list[event_idx].event_start_time;
            *event_duration = event_list[event_idx].event_duration;
            *event_id = event_list[event_idx].event_id;
            status = OK;

            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"One event found S:%hu Id:%hu. Event offset: %u",
                        service_ref->service_id,*event_id,event_idx));
        }
    }
    else
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"No events found for this service in CAL"));
    }

    EITDB_FUNC_EXIT(status);
    return(status);
}

#endif
/******************************************************************************
 *
 *  Function Name : Cal_GetDVBExtendedEventInfo
 *
 *  Description   : Gets event description or long synopsis fror the specified event
 *
 *  Params        : [IN]  const DVB_EVENT_REF *dvb_event_ref
 *                  [OUT] USHORT *max_size
 *                  [OUT] UBYTE *event_description
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
STATUS Cal_GetDVBExtendedEventInfo(const DVB_EVENT_REF *dvb_event_ref,
                                          UBYTE *event_description, USHORT *max_size)
{
    STATUS ret_status = NOT_OK;
    ULONG num_of_events = 0;
    CAL_EVENT_INFO *eit_service_ptr = NULL;
    CAL_EVENT_INFO *event_ptr = NULL;
    SERVICE_REF service_ref = {0};
    UBYTE err = OS_TIMEOUT;

    if((dvb_event_ref != NULL) && (event_description != NULL) && (max_size != NULL))
    {
        service_ref.service_id = dvb_event_ref->service_id;
        service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
        service_ref.original_network_id = dvb_event_ref->original_network_id;

        /*ULive01728230*/
        EVENT_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            eit_service_ptr = GetInbandEitService(&service_ref, &num_of_events);

            if(NULL != eit_service_ptr)
            {
                event_ptr = CAL_GetEventByEventId((CAL_EVENT_INFO*)eit_service_ptr, dvb_event_ref->event_id, num_of_events);

                if(NULL != event_ptr)
                {
                    if((NULL != event_ptr->long_synopsis_mem_block.tag) &&
                       (NULL != event_ptr->long_synopsis_mem_block.ptr))
                    {
                        CopyStringFromSourceToDestBuffer(event_ptr->long_synopsis_mem_block.ptr,
                                                         event_description,
                                                         event_ptr->long_synopsis_length,
                                                         max_size);

                        CAL_MSG_L2((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "Cal_GetDVBExtendedEventInfo",
                                    "Event found in cache, long synopsis length %u",
                                    *max_size));

                        ret_status = OK;

                    }
                    else
                    {
                        CAL_MSG_L2((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "Cal_GetDVBExtendedEventInfo",
                                    "tag 0x%x",
                                    event_ptr->long_synopsis_mem_block.tag));

                    }
                }
            }
            else
            {
                CAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "Cal_GetEventInfoByEventId",
                     "ERROR: service not found event_ref %u %u %u %u",
                     dvb_event_ref->event_id,
                     dvb_event_ref->service_id,
                     dvb_event_ref->transport_stream_id,
                     dvb_event_ref->original_network_id));
            }

            EVENT_LIST_SEM_POST();
        }

    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : CALCridInfoInband
 *
 *  Description   :Gets crid info from Inband
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
 /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
STATUS CALCridInfoInband(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info)
{
    SERVICE_REF serv_ref = {0};
    USHORT event_id = 0;
    CAL_EVENT_INFO *cal_event_list_initial = NULL;
    ULONG num_of_events = 0;
    CAL_EVENT_INFO *event_info = NULL;
    STATUS status = NOT_OK;
    UBYTE err = OS_TIMEOUT;

    CalGetServiceRefByEventRef(event_ref, &serv_ref, &event_id);

    if (NULL != crid_info)
    {
        /*ULive01728230*/
        EVENT_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            cal_event_list_initial = GetInbandEitService(&serv_ref, &num_of_events);

            if (NULL != cal_event_list_initial)
            {
                event_info = CAL_GetEventByEventId(cal_event_list_initial, event_id, num_of_events);

                if (NULL != event_info)
                {
                    crid_info->series_id = event_info->crid_info.series_id;
                    crid_info->series_exp_date = event_info->crid_info.series_exp_date;
                    crid_info->upid = event_info->crid_info.upid;
                    crid_info->upid_exp_date = event_info->crid_info.upid_exp_date;

                    status = OK;

                    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "CALCridInfoInband",
                            "Crid Info Available Inband for event ref event id [%d] serv id [%d] Ts id [%d] Net id [%d]",
                            event_ref->event_id,event_ref->service_id,event_ref->transport_stream_id,event_ref->original_network_id));
                }
            }

            EVENT_LIST_SEM_POST();
        }
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : CALGetCridInfoGridResponse
 *
 *  Description   :Gets crid info from Last grid Response
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
 /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
STATUS CALGetCridInfoGridResponse(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info)
{
    SERVICE_REF service_ref = {0};
    USHORT event_id = 0;
    CAL_GRID_WINDOW_EV *ev_ptr = NULL;
    STATUS status = NOT_OK;

    if (NULL != crid_info)
    {
        CalGetServiceRefByEventRef(event_ref, &service_ref, &event_id);

        ev_ptr = Cal_GetEventDetailsFromGridResp(event_id, &service_ref);

        if (NULL != ev_ptr)
        {
            crid_info->series_id = ev_ptr->crid_info.series_id;
            crid_info->series_exp_date = ev_ptr->crid_info.series_exp_date;
            crid_info->upid = ev_ptr->crid_info.upid;
            crid_info->upid_exp_date = ev_ptr->crid_info.upid_exp_date;

            status = OK;
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "CALGetCridInfoGridResponse", "CridInfo In Last Grid Response event id [%d] service id[%d]",event_ref->event_id, event_ref->service_id));
        }
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name : Cal_GetCridInfoOOB
 *
 *  Description   :Gets crid info from OOB cache
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
 /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
STATUS Cal_GetCridInfoOOB(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info)
{
    SERVICE_REF service_ref = {0};
    USHORT event_id = 0;
    CAL_EVENT_INFO *ev_ptr = NULL;
    STATUS status = NOT_OK;

    if (NULL != crid_info)
    {
        CalGetServiceRefByEventRef(event_ref, &service_ref, &event_id);
#if ! (defined IP_CMDC_EIT_CLIENT || defined SI_PREFERRED_FROM_IP_OVER_SAT)
        if(OK == IsServiceAvailableInCAL(&service_ref))
#endif
        {
            ev_ptr = CalGetEventDetailsFromOOB(event_id, &service_ref);
            if (NULL != ev_ptr)
            {
                crid_info->series_id = ev_ptr->crid_info.series_id;
                crid_info->series_exp_date = ev_ptr->crid_info.series_exp_date;
                crid_info->upid = ev_ptr->crid_info.upid;
                crid_info->upid_exp_date = ev_ptr->crid_info.upid_exp_date;

                status = OK;
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "Cal_GetCridInfoOOB", "CridInfo In Last cache event id [%d] service id[%d]",event_ref->event_id, event_ref->service_id));
            }
            else
            {
                /*If event is not present in cache then fetch from out of band*/
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "Cal_GetCridInfoOOB", "Cache MISS Going OOB for event id [%d] service id[%d]",event_ref->event_id, event_ref->service_id));

                status = CALCridInfoRequest(event_ref, crid_info);
                if(status!=OK)
                {
                    status = ERROR;
                }
            }
        }
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : Cal_GetExtendedEventInfoOOB
 *
 *  Description   :Gets crid info from OOB cache
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
 /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
STATUS Cal_GetExtendedEventInfoOOB(DVB_EVENT_REF *event_ref, EXTENDED_EVENT_INFO *event_extended_info)
{
    SERVICE_REF service_ref = {0};
    USHORT event_id = 0;
    CAL_EVENT_INFO *ev_ptr = NULL;
    STATUS status = NOT_OK;

    if (NULL != event_extended_info)
    {
        CalGetServiceRefByEventRef(event_ref, &service_ref, &event_id);
#if ! (defined IP_CMDC_EIT_CLIENT || defined SI_PREFERRED_FROM_IP_OVER_SAT)
        if(OK == IsServiceAvailableInCAL(&service_ref))
#endif
        {
            ev_ptr = CalGetEventDetailsFromOOB(event_id, &service_ref);
            if (NULL != ev_ptr)
            {
                event_extended_info->event_content = ev_ptr->event_content;
                event_extended_info->event_genre = ev_ptr->event_genre;
                event_extended_info->event_rating = ev_ptr->event_rating;
                event_extended_info->event_duration = ev_ptr->event_duration;

                if (event_extended_info->event_synopsis != NULL)
                {
                    (void)memcpy(event_extended_info->event_synopsis, ev_ptr->synopsis_mem_block.ptr, ev_ptr->synopsis_length);
                    event_extended_info->event_synopsis_length = ev_ptr->synopsis_length;
                }

                if (event_extended_info->event_title != NULL)
                {
                    (void)memcpy(event_extended_info->event_title, ev_ptr->event_name, ev_ptr->event_title_length);
                    event_extended_info->event_title_length = ev_ptr->event_title_length;
                }

                status = OK;
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "Cal_GetExtendedEventInfoOOB", "CridInfo In Last Grid Response event id [%d] service id[%d]",event_ref->event_id, event_ref->service_id));
            }
            else
            {
                /*If event is not present in cache then fetch from out of band*/
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "Cal_GetExtendedEventInfoOOB", "Cache MISS Going OOB for event id [%d] service id[%d]",event_ref->event_id, event_ref->service_id));

                status = Cal_GetOOBExtendedEventInfo(event_extended_info,
                            &service_ref,event_id);
                if(status!=OK)
                {
                    status = ERROR;
                }
            }
        }
    }

    return status;
}

STATUS Cal_GetSchGridEventInfoOOB(DVB_EVENT_REF *event_ref,
                                                GENRE_SCH_GRID_EVENT *sch_grid_event)
{
    STATUS status           = NOT_OK;
    SERVICE_REF service_ref = {0};
    USHORT event_id         = 0;
    CAL_EVENT_INFO *ev_ptr  = NULL;

    if (NULL != sch_grid_event)
    {
        CalGetServiceRefByEventRef(event_ref, &service_ref, &event_id);
#if ! (defined IP_CMDC_EIT_CLIENT || defined SI_PREFERRED_FROM_IP_OVER_SAT)
        if(OK == IsServiceAvailableInCAL(&service_ref))
#endif
        {
            ev_ptr = CalGetEventDetailsFromOOB(event_id, &service_ref);
            if (NULL != ev_ptr)
            {
                sch_grid_event->event_content = ev_ptr->event_content;
                sch_grid_event->event_genre = ev_ptr->event_genre;
                sch_grid_event->event_rating = ev_ptr->event_rating;
                sch_grid_event->event_duration = ev_ptr->event_duration;
                sch_grid_event->event_start_day = ev_ptr->event_start_day;
                sch_grid_event->event_start_time = ev_ptr->event_start_time;
                sch_grid_event->event_id = ev_ptr->event_id;

                if (sch_grid_event->event_name != NULL)
                {
                    (void)memcpy(sch_grid_event->event_name, ev_ptr->event_name, ev_ptr->event_title_length);
                }

                status = OK;
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "CALGetSchGridEventInfoOOB", "CridInfo In Last Grid Response event id [%d] service id[%d]",event_ref->event_id, event_ref->service_id));
            }
            else
            {
                /*If event is not present in cache then fetch from out of band*/
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "Cal_GetSchGridEventInfoOOB", "Cache MISS Going OOB for event id [%d] service id[%d]",event_ref->event_id, event_ref->service_id));

                status = Cal_GetOOBExtendedEventInfobyEventID(sch_grid_event,
                            &service_ref,event_id, EPGE_NV_MAX_EVENT_NAME_SIZE+1);
                if(status!=OK)
                {
                    status = ERROR;
                }
            }
        }
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : CalGetServiceRefByEventRef
 *
 *  Description   :Gets service ref and event id from event ref
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void CalGetServiceRefByEventRef(DVB_EVENT_REF *event_ref, SERVICE_REF *serv_ref, USHORT *event_id)
{
    *event_id = event_ref->event_id;

    serv_ref->service_id = event_ref->service_id;
    serv_ref->transport_stream_id = event_ref->transport_stream_id;
    serv_ref ->original_network_id = event_ref->original_network_id;
}

/******************************************************************************
 *
 *  Function Name : Cal_GetExtendedEventInfo
 *
 *  Description   : Gets extended event info
 *
 *  Params        : [IN]  SERVICE_REF *service_ref
 *                  [IN]  event_id
 *                  [OUT] EXTENDED_EVENT_INFO *p_event_info
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
STATUS Cal_GetExtendedEventInfo(EXTENDED_EVENT_INFO *p_event_info,
                                const SERVICE_REF *service_ref,
                                USHORT event_id)
{
    CAL_EVENT_INFO *service_ev_list = NULL;
    ULONG num_of_events = 0;
    STATUS ret_status = NOT_OK;
    CAL_EVENT_INFO *event_info = NULL;
    USHORT temp_len = 0;
    UBYTE err = OS_TIMEOUT;

    if(NULL != p_event_info)
    {
        /*ULive01728230*/
        EVENT_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            service_ev_list = GetInbandEitService(service_ref, &num_of_events);

            if(NULL != service_ev_list)
            {
                event_info = CAL_GetEventByEventId((CAL_EVENT_INFO *)service_ev_list,
                event_id,
                num_of_events);


                if(NULL != event_info)
                {/* Event found in inband-cache */

                    p_event_info->event_rating = event_info->event_rating;

                    p_event_info->event_genre = event_info->event_genre;
                    p_event_info->event_content = event_info->event_content;

                    /* Copy event title */
                    if(p_event_info->event_title != NULL)
                    {
                        temp_len = (USHORT)p_event_info->event_title_length;

                        CopyStringFromSourceToDestBuffer(&(event_info->event_name[0]),
                        p_event_info->event_title,
                        event_info->event_title_length,
                        &temp_len);

                    }
                    else
                    {
                        CAL_MSG((CORE_SEVERITY_HIGH_REPORT,
                        INS_FILE_LINE,
                        "Cal_GetExtendedEventInfo",
                        "event_info->event_name = %d , p_event_info->event_title  = %d"
                        ,event_info->event_name ,p_event_info->event_title ));

                    }

                    /* Copying synopsis */
                    if(NULL != event_info->synopsis_mem_block.ptr)
                    {
                        temp_len = (USHORT)p_event_info->event_synopsis_length;
                        CopyStringFromSourceToDestBuffer((UBYTE *)event_info->synopsis_mem_block.ptr,
                        p_event_info->event_synopsis,
                        event_info->synopsis_length,
                        &temp_len);
                    }

                    p_event_info->event_duration = event_info->event_duration;

                    ret_status = OK;
                }
                else
                {
                    CAL_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "Cal_GetExtendedEventInfoByEventId",
                    "event %u not found in inband-cache, query out of band", event_id));

                    /*ret_status = SendCmdcSIExtendedEventInfoReq(p_event_info, service_ref, event_id); */
                }
            }
            else
            {
                    CAL_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "Cal_GetExtendedEventInfo",
                            "ERROR: Service not found event_ref %u %u %u %u",
                            event_id,
                            service_ref->service_id,
                            service_ref->transport_stream_id,
                            service_ref->original_network_id));
            }

            EVENT_LIST_SEM_POST();
        }

    }
    else
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_GetExtendedEventInfoByEventId",
                   "p_event_info = %d", p_event_info));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : CheckIfOobGridQueryRequired
 *
 *  Description   : Function checks whether inband eit cached, can fulfill grid
 *                  window request or not
 *
 *  Params        : [IN] TIME_STAMP request_start_time,
 *                  [IN] TIME_STAMP request_end_time,
 *                  [IN] UBYTE max_num_of_events,
 *                  [IN] SERVICE_REF *service_ref
 *  Changes       : none
 *  Returns       : STATUS OK     if on demand query is not required
 *                         NOT_OK if on demand grid query is required
 ******************************************************************************/
 /*ULive01740769*/
STATUS CheckIfOobGridQueryRequired(TIME_STAMP request_start_time,
                                             TIME_STAMP request_end_time,
                                             const SERVICE_REF *service_ref,
                                             UBYTE max_num_events)
{
    STATUS ret_status = NOT_OK;
    CAL_EVENT_INFO *cal_event_info = NULL;
    ULONG num_of_events = 0;
    ULONG indx = 0;
    TIME_STAMP event_start_time = 0;
    TIME_STAMP event_end_time = 0;
    UBYTE event_count = 0;
    UBYTE err = OS_TIMEOUT;

    PRINT_SERVICE_REF(*service_ref);

    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        cal_event_info = GetInbandEitService(service_ref, &num_of_events);

        if (NULL != cal_event_info)
        {
            for (indx = 0; indx < num_of_events; indx++)
            {
                GetEventStartEndTime(cal_event_info, &event_start_time, &event_end_time);

                /*Check if the event is present within the Window Requested */
                if ((event_start_time < request_end_time) && (event_end_time > request_start_time))
                {

                    event_count ++;

                    /*
                    If event_count is equal to max events requested or Event End time is >= request end time
                    then the data required is present in the Inband
                    */
                    if ((event_count == max_num_events) || (event_end_time >= request_end_time))
                    {
                        ret_status = OK;

                        CAL_MSG((CORE_SEVERITY_NONE,
                                                      INS_FILE_LINE,
                                                      "CheckIfOobGridQueryRequired",
                                                      "Cached data is enough to meet the req, num_events_passed is [%d] Duration [%d] ", max_num_events, (request_end_time-request_start_time)));

                        break;
                    }

                }

                cal_event_info ++;
            }
        }

        EVENT_LIST_SEM_POST();
    }

    PRINT_RETURN_STATUS(ret_status);

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : GetLastCachedEvEndTime
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
TIME_STAMP GetLastCachedEvEndTime(const SERVICE_REF *service_ref)
{
    TIME_STAMP last_cached_ev_end_time = 0;
    CAL_EVENT_INFO *ev_list = NULL;
    ULONG num_of_cached_events = 0;
    NDS_TIME ev_time = {0};
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if(OS_NO_ERR == err)
    {
        ev_list = (CAL_EVENT_INFO*)GetInbandEitService(service_ref, &num_of_cached_events);

        if(NULL != ev_list)
        {
            ev_time.mjd = ev_list[num_of_cached_events - 1].event_start_day;
            ev_time.mutc = ev_list[num_of_cached_events - 1].event_start_time;

            last_cached_ev_end_time =
            (ConvertNdsTimeToTimeStamp(&ev_time) + ev_list[num_of_cached_events - 1].event_duration);
        }

        EVENT_LIST_SEM_POST();
    }
    return last_cached_ev_end_time;
}

/****************************************************************************
*
*  Function Name :  GetFirstCachedEvStartTime
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
TIME_STAMP GetFirstCachedEvStartTime(const SERVICE_REF *service_ref)
{
    TIME_STAMP first_cached_ev_start_time = 0;
    CAL_EVENT_INFO *ev_list = NULL;
    ULONG num_of_cached_events = 0;
    NDS_TIME ev_time = {0};
    UBYTE err = OS_TIMEOUT;

    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        ev_list = (CAL_EVENT_INFO*)GetInbandEitService(service_ref, &num_of_cached_events);

        if(NULL != ev_list)
        {
            ev_time.mjd = ev_list[0].event_start_day;
            ev_time.mutc = ev_list[0].event_start_time;

            first_cached_ev_start_time = ConvertNdsTimeToTimeStamp(&ev_time);
        }

        EVENT_LIST_SEM_POST();
    }

    return first_cached_ev_start_time;
}

/******************************************************************************
 *
 *  Function Name : CopyExtendedEventInfoFromGridResps
 *
 *  Description   : Copy Extended event info from grid response
 *
 *  Params        : [IN/OUT] EXTENDED_EVENT_INFO *event_info
 *                  [IN]     const CAL_GRID_EV *grid_ev
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS CopyExtendedEventInfoFromGridResp(EXTENDED_EVENT_INFO *event_info,
                                         USHORT event_id,
                                         const SERVICE_REF *service_ref)
{
    CAL_GRID_WINDOW_EV *ev_ptr = NULL;
    STATUS ret_status = NOT_OK;

    ev_ptr = Cal_GetEventDetailsFromGridResp(event_id, service_ref);

    if(NULL != ev_ptr)
    {
        event_info->event_duration = ev_ptr->event_duration;
        event_info->event_genre = ev_ptr->event_genre;
        event_info->event_rating = ev_ptr->event_rating;

        if((NULL != event_info->event_synopsis)&&
           (0 < ev_ptr->synopsis_len))
        {
            (void)memcpy((void*)event_info->event_synopsis,
                         (void*)ev_ptr->synopsis,
                         ev_ptr->synopsis_len);
        }

        if(NULL != event_info->event_title)
        {
            (void)memcpy((void*)event_info->event_title,
                         (void*)ev_ptr->event_title,
                         ev_ptr->event_title_length);

            ret_status = OK;
        }
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : CopyGenreSchGridEventFromGridResp
 *
 *  Description   : Copy grid event from grid response
 *
 *  Params        : [IN]  const CAL_GRID_EV *grid_ev
 *                : [IN]  UBYTE max_size
 *                  [OUT] GENRE_SCH_GRID_EVENT *event_info
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS CopyGenreSchGridEventFromGridResp(GENRE_SCH_GRID_EVENT *event_info,
                                         USHORT event_id,
                                         SERVICE_REF *service_ref,
                                         UBYTE max_size)
{
    CAL_GRID_WINDOW_EV *ev_ptr = NULL;
    STATUS ret_status = NOT_OK;

    ev_ptr = Cal_GetEventDetailsFromGridResp(event_id, service_ref);

    if(NULL != ev_ptr)
    {
        ret_status = CopyGenreSchGridEvent(event_info, ev_ptr, max_size);
    }

    PRINT_RETURN_STATUS(ret_status);

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : CopyGenreSchGridEvent
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS CopyGenreSchGridEvent(GENRE_SCH_GRID_EVENT *event_info,
                                    CAL_GRID_WINDOW_EV *ev_ptr,
                                    UBYTE max_size)
{
    STATUS ret_status = NOT_OK;
    UBYTE event_title_length = 0;

    event_info->event_content = ev_ptr->event_content;
    event_info->event_duration = ev_ptr->event_duration;
    event_info->event_id = ev_ptr->event_id;
    event_info->event_genre = ev_ptr->event_genre;
    event_info->event_rating = ev_ptr->event_rating;

    /* Convert event start date and time to timestamp */
    event_info->event_start_time = ev_ptr->start_date_time.mutc;
    event_info->event_start_day = ev_ptr->start_date_time.mjd;

    if(NULL != event_info->event_name)
    {
        event_title_length = (max_size < ev_ptr->event_title_length)? max_size:ev_ptr->event_title_length;
        (void)memcpy((void*)event_info->event_name,
                     (void*)ev_ptr->event_title,
                     event_title_length);

        ret_status = OK;
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : Cal_ProcessGridWindowInBandEvents
 *  Description   : It will try to serve grid window request from the cached EIT
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS Cal_ProcessGridWindowInBandEvents(TIME_STAMP request_start_time,
                                         TIME_STAMP request_end_time,
                                         const SERVICE_REF *service_ref,
                                         GRID_EVENT_INFO *grid_resp_ev,
                                         const GRID_WINDOW_RESP *grid_resp,
                                         UBYTE *total_events_retrieved,
                                         USHORT info_req_flag)
{
    TIME_STAMP ev_start_time = 0;
    TIME_STAMP ev_end_time = 0;
    ULONG num_of_cached_events = 0;
    UBYTE event_indx = 0;
    CAL_EVENT_INFO *ev_list = NULL;
    UBYTE events_copied = 0;
    STATUS ret_status = OK;
    UBYTE max_num_of_events = grid_resp->no_of_events;
    UBYTE err = OS_TIMEOUT;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_ProcessGridWindowInBandEvents",
             "service_ref 0x%x 0x%x 0x%x",
             service_ref->service_id,
             service_ref->transport_stream_id,
             service_ref->original_network_id));
    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        ev_list = (CAL_EVENT_INFO*)GetInbandEitService(service_ref, &num_of_cached_events);

        if(NULL != ev_list)
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "Cal_ProcessGridWindowInBandEvents",
                    "max_num_of_events %u  num_of_cached_events %u",
                    max_num_of_events,
                    num_of_cached_events));


            /* ULive01258629 */
            while((events_copied < max_num_of_events) &&
            (event_indx < num_of_cached_events))
            {
                GetEventStartEndTime(&ev_list[event_indx], &ev_start_time, &ev_end_time) ;

                if((ev_end_time > request_start_time)&&
                (ev_start_time < request_end_time))
                {
                    events_copied++;

                    ExtractEitInfo(&ev_list[event_indx], grid_resp_ev, info_req_flag, grid_resp) ;

                    CAL_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "Cal_ProcessGridWindowInBandEvents",
                            "event_id %u event_name_length %u event_name %s",
                            grid_resp_ev->event_id,
                            ev_list[event_indx].event_title_length,
                            grid_resp_ev->event_title));

                    grid_resp_ev++;
                }

                event_indx++;
            }

            (*total_events_retrieved) = events_copied;

        }
        else
        {
            CAL_MSG((CORE_SEVERITY_CAUTION,
                    INS_FILE_LINE,
                    "Cal_ProcessGridWindowInBandEvents",
                    "ERROR: requested service is not found in cache"));

            ret_status = NOT_OK;
        }

        EVENT_LIST_SEM_POST();
    }
    return ret_status;
}


/****************************************************************************
*
*  Function Name:  ExtractEitInfo
*  Description   : Put inband event information in application buffer
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void ExtractEitInfo(CAL_EVENT_INFO *evList, GRID_EVENT_INFO *gridRespEv, USHORT info_req_flag, const GRID_WINDOW_RESP *grid_resp)
{
    gridRespEv->event_id = evList->event_id;

    gridRespEv->start_date_time.mjd = evList->event_start_day;
    gridRespEv->start_date_time.mutc = evList->event_start_time;

    gridRespEv->event_rating = evList->event_rating;
    /* ULive01492085 */
    gridRespEv->user_nibble = evList->event_genre;
    gridRespEv->event_duration = evList->event_duration;
    gridRespEv->event_content = evList->event_content;

    /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
    gridRespEv->event_crid_info->upid = evList->crid_info.upid;
    gridRespEv->event_crid_info->upid_exp_date = evList->crid_info.upid_exp_date;
    gridRespEv->event_crid_info->series_id = evList->crid_info.series_id;
    gridRespEv->event_crid_info->series_exp_date = evList->crid_info.series_exp_date;

    /* Copy event title */
    CopyEventTitle(evList, gridRespEv, grid_resp->max_title_length) ;

    CopyEventSynopsis(evList, gridRespEv, info_req_flag, grid_resp->max_synopsis_length) ;
}


/****************************************************************************
*
*  Function Name:  GetEventStartEndTime
*  Description   : Get evnt start and end date time
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
static void GetEventStartEndTime(CAL_EVENT_INFO *evList, TIME_STAMP *evStartTime, TIME_STAMP *evEndTime)
{
    NDS_TIME ev_time = {0};

    ev_time.mjd = evList->event_start_day ;
    ev_time.mutc = evList->event_start_time ;

    *evStartTime = ConvertNdsTimeToTimeStamp(&ev_time);
    *evEndTime = *evStartTime + evList->event_duration;
}


/****************************************************************************
*
*  Function Name:  CopyEventSynopsis
*  Description   : Copy event synopsis from inband cache to application buffer
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
static void CopyEventSynopsis(CAL_EVENT_INFO *evList,
                                GRID_EVENT_INFO *gridRespEv,
                                USHORT info_req_flag,
                                UBYTE maxSynopsisLen)
{
    USHORT strLen = 0;

    if( (NULL != gridRespEv->synopsis) &&
        (OOB_EI_IX_INCLUDE_SYNOPSIS & info_req_flag) &&
       (NULL != evList->synopsis_mem_block.tag) &&
       (NULL != evList->synopsis_mem_block.ptr))
    {
            /* Copy event synopsis */
            strLen = maxSynopsisLen;

            CopyStringFromSourceToDestBuffer(evList->synopsis_mem_block.ptr,
                                                   gridRespEv->synopsis,
                                                   evList->synopsis_length,
                                                   &strLen);
    }
}


/****************************************************************************
*
*  Function Name:  CopyEventTitle
*  Description   :Copy event title from inband cache to application buffer
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
static void CopyEventTitle(CAL_EVENT_INFO *evList,
                                GRID_EVENT_INFO *gridRespEv,
                                UBYTE maxTitleLen)
{
    USHORT strLen = maxTitleLen;

    CopyStringFromSourceToDestBuffer(&evList->event_name[0],
                                         gridRespEv->event_title,
                                         evList->event_title_length,
                                         &strLen);
}


/****************************************************************************
*
*  Function Name:  CopyGridTitle
*  Description   :Copy event title from grid buffer to application buffer
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
/*ULive01498849 */
static void CopyGridTitle(CAL_GRID_WINDOW_EV *resp_ev,
                         GRID_EVENT_INFO *app_ev,
                         UBYTE max_title_length)
{
    USHORT dest_len = max_title_length;

    CopyStringFromSourceToDestBuffer(resp_ev->event_title,
                                        app_ev->event_title,
                                        (USHORT)resp_ev->event_title_length,
                                        &dest_len);
}


/****************************************************************************
*
*  Function Name:  CopyGridSynopsis
*  Description   :Copy event synopsis from grid buffer to application buffer
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
/*ULive01498849 */
static void CopyGridSynopsis(CAL_GRID_WINDOW_EV *resp_ev,
                        GRID_EVENT_INFO *app_ev,
                        UBYTE max_synopsis_length,
                        USHORT grid_flag)
{
    USHORT synopsis_length = max_synopsis_length;

    if (OOB_EI_IX_INCLUDE_SYNOPSIS & grid_flag)
    {
        CopyStringFromSourceToDestBuffer(resp_ev->synopsis,
                                        app_ev->synopsis,
                                        (USHORT)resp_ev->synopsis_len,
                                           &synopsis_length);
    }
}

#endif /* IP_CMDC_SI_CLIENT */


