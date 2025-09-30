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
*  Originated       : 30/6/2011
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
/* Supress warnings from header file */
/*lint -e19 -e10*/
/* ANSI includes */
#include <string.h> /* for memcpy */

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "coredbg.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "mem_obj.h"

#include "dp_common.h"

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
/*lint +e19 +e10*/

#ifdef IP_CMDC_SI_CLIENT
/* Session object pool */
static CAL_SESSION cal_session_obj_list[CAL_MAX_NUM_REQUESTS];

OS_EVENT *f_cal_sync_sem = NULL;

OS_EVENT* g_cal_service_list_sem  = NULL;
OS_EVENT* g_cal_event_list_sem = NULL;
OS_EVENT* g_cal_oob_list_sem = NULL;

/* Session object semaphore pool */
static CAL_SESSION_SEM cal_session_sem_list[CAL_MAX_SIMUL_SYNC_REQS];


/* Function Prototypes */
static void CreateCalSessionSemaphores(void);
static OS_EVENT* RequestCalSessionSem(void);
static void ReleaseCalSessionSem(OS_EVENT* cal_session_sem);


/******************************************************************************
 *
 *  Function Name : CreateCalSessionSemaphores
 *  Description   : Creates cal session semaphore
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void CreateCalSessionSemaphores(void)
{
    USHORT sem_list_index = 0;

    for(sem_list_index = 0; sem_list_index < CAL_MAX_SIMUL_SYNC_REQS; sem_list_index++)
    {
        cal_session_sem_list[sem_list_index].in_use = FALSE;
        cal_session_sem_list[sem_list_index].cal_session_sem = OSSemCreate(0);
    }

    f_cal_sync_sem = OSSemCreate(1);
    return;
}


/******************************************************************************
 *
 *  Function Name : RequestCalSessionSem
 *  Description   : Gets cal session semaphore
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : OS_EVENT *cal_session_sem
 *
 ******************************************************************************/
static OS_EVENT* RequestCalSessionSem(void)
{
    OS_EVENT *cal_session_sem = NULL;
    USHORT sem_list_index = 0;

    for(sem_list_index = 0; sem_list_index < CAL_MAX_SIMUL_SYNC_REQS; sem_list_index++)
    {
        if(cal_session_sem_list[sem_list_index].in_use == FALSE)
        {
            cal_session_sem_list[sem_list_index].in_use = TRUE;
            cal_session_sem = cal_session_sem_list[sem_list_index].cal_session_sem;
            break;
        }
    }

    return cal_session_sem;
}


/******************************************************************************
 *
 *  Function Name : ReleaseCalSessionSem
 *  Description   : Release cal session semaphore
 *
 *  Params        : [IN] OS_EVENT* cal_session_sem
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void ReleaseCalSessionSem(OS_EVENT* cal_session_sem)
{
    USHORT sem_list_index = 0;

    for(sem_list_index = 0; sem_list_index < CAL_MAX_SIMUL_SYNC_REQS; sem_list_index++)
    {
        if(cal_session_sem_list[sem_list_index].cal_session_sem == cal_session_sem)
        {
            cal_session_sem_list[sem_list_index].in_use = FALSE;

            CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReleaseCalSessionSem", "Releasing Semaphore %x", cal_session_sem));
		 
            break;
        }
    }

    return;
}

/******************************************************************************
 *
 *  Function Name : Cal_CreateSIProtectionSemaphores
 *  Description   : Creates the semaphore for 
 *
 *  Params        : void
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
 /*Ulive1728230*/
void Cal_CreateSIProtectionSemaphores(void)
{
	g_cal_service_list_sem = OSSemCreate(1);

	if (NULL == g_cal_service_list_sem)
	{
		CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"Cal_CreateSIProtectionSemaphores","g_cal_service_list_sem sem creation failed"));	
	}
	
	g_cal_event_list_sem = OSSemCreate(1);

	if (NULL == g_cal_event_list_sem)
	{
		CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"Cal_CreateSIProtectionSemaphore ","g_cal_event_list_sem sem creation failed"));	
	}

	g_cal_oob_list_sem = OSSemCreate(1);

	if (NULL == g_cal_oob_list_sem)
	{
		CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"Cal_CreateSIProtectionSemaphore ","g_cal_oob_list_sem sem creation failed"));	
	}
	
}

/******************************************************************************
 *
 *  Function Name : InitCalSessionObj
 *  Description   : Initialise cal session object
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void InitCalSessionObj(void)
{
    USHORT obj_list_indx = 0;

    /* Create session semaphore */
    CreateCalSessionSemaphores();

    for(obj_list_indx = 0; obj_list_indx < CAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        cal_session_obj_list[obj_list_indx].in_use = FALSE;
        cal_session_obj_list[obj_list_indx].cal_timer_id = INVALID_TIMER_ID ;
        cal_session_obj_list[obj_list_indx].cal_status = NOT_OK;
        cal_session_obj_list[obj_list_indx].cal_session_sem = NULL;
        cal_session_obj_list[obj_list_indx].bouquet_id = 0;
        cal_session_obj_list[obj_list_indx].req_id = (CAL_REQ_ID)0xffff;
        cal_session_obj_list[obj_list_indx].cmdc_req_handle = CMDC_API_INVALID_HANDLE;
        cal_session_obj_list[obj_list_indx].prop_coll_handle = CMDC_API_INVALID_HANDLE;
        cal_session_obj_list[obj_list_indx].is_bat_changed = FALSE;
        cal_session_obj_list[obj_list_indx].num_of_serv_acquired = 0;
        ClearCalInfoReq(&cal_session_obj_list[obj_list_indx].cal_info_request);
        /*ULive01730203*/       
    }
}


/******************************************************************************
 *
 *  Function Name : ClearCalInfoReq
 *  Description   :Clears cal info request structure members
 *
 *  Params        : CAL_INFO_REQ
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
/*ULive01730203*/	
void ClearCalInfoReq(CAL_INFO_REQ *cal_info_req)
{
	cal_info_req->callback = NULL;
	cal_info_req->cal_req_id = (CAL_REQ_ID)0xffff;
	cal_info_req->req_type = INVALID_REQ_TYPE;
	cal_info_req->synch = FALSE;
	(void)memset((void *)&cal_info_req->info_req, 0, sizeof(cal_info_req->info_req));
	cal_info_req->time_out = 0;
}
/******************************************************************************
 *
 *  Function Name : RequestCalSessionObj
 *  Description   : Gets cal session object
 *
 *  Params        : [IN] const CAL_INFO_REQ *cal_info_req,
 *                  [IN] MEMORY_TAG cal_info_resp_tag,
 *                  [IN] CAL_SESSION **cal_session_obj,
 *                  [IN] BOOLEAN oob
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS RequestCalSessionObj(const CAL_INFO_REQ *cal_info_req,
                            CAL_SESSION **cal_session_obj)

{
    OS_EVENT *cal_session_sem = NULL;
    STATUS  ret_status = NOT_OK;
    USHORT obj_list_indx = 0;
    UBYTE err = 0;

    OSSemPend(f_cal_sync_sem, 0, &err);

    for(obj_list_indx = 0; obj_list_indx < CAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        if(FALSE == cal_session_obj_list[obj_list_indx].in_use)
        {
            cal_session_obj_list[obj_list_indx].in_use = TRUE;

            /* Get request identifier */
            GetCalRequestId((USHORT *)&cal_info_req->cal_req_id);
            /*ULive01722071*/
            (void)memcpy((void*)&cal_session_obj_list[obj_list_indx].cal_info_request,
                         (void*)cal_info_req,
                         sizeof(CAL_INFO_REQ));

            if(TRUE == cal_info_req->synch)
            {
                if(NULL != (cal_session_sem = RequestCalSessionSem()))
                {
                    cal_session_obj_list[obj_list_indx].cal_session_sem = cal_session_sem;
                    ret_status = OK;
                }
                else
                {
                    cal_session_obj_list[obj_list_indx].in_use = FALSE;

                    CAL_MSG((CORE_SEVERITY_CAUTION,
                             INS_FILE_LINE,
                             "RequestCalSessionObj",
                             "RequestCalSessionSem failed"));

                    continue;
                }
            }
            else
            {
                ret_status = OK;
            }

            cal_session_obj_list[obj_list_indx].req_id = cal_info_req->cal_req_id;

            (*cal_session_obj) = &cal_session_obj_list[obj_list_indx];

            break;
        }
    }

    OSSemPost(f_cal_sync_sem);

    return ret_status;
}
/*ULive01729047*/
/******************************************************************************
 *
 *  Function Name : GetCalSessionObjBySIReqId
 *  Description   : Gets cal session object by session id
 *
 *  Params        : [IN]  USHORT si_req_id   session id
 *                  [OUT] CAL_SESSION **cal_session   session object
 *  Changes       :    none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetCalSessionObjBySIReqId(USHORT si_req_id, CAL_SESSION * * cal_session)
{
    STATUS ret_status = NOT_OK;
    USHORT obj_list_indx = 0;

    for(obj_list_indx = 0; obj_list_indx < CAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        if (cal_session_obj_list[obj_list_indx].cal_info_request.req_type == GRID_REQ)
        {
            if(cal_session_obj_list[obj_list_indx].cal_info_request.info_req.cmdc_req.grid_window_req.si_session_id == si_req_id)
            {
                *cal_session = &cal_session_obj_list[obj_list_indx];
                ret_status  = OK;
                break;
            }
        }
    }

    if(OK != ret_status )
    {
        CAL_MSG((CORE_SEVERITY_CRITICAL,
                 INS_FILE_LINE,
                 "GetCalSessionObjByReqId",
                 "Session object not found cal_request_id %u", si_req_id));

    }

    return ret_status ;
}


/******************************************************************************
 *
 *  Function Name : GetCalSessionObjByReqId
 *  Description   : Gets cal session object by session id
 *
 *  Params        : [IN]  CAL_REQ_ID cal_req_id   session id
 *                  [OUT] CAL_SESSION **cal_session   session object
 *  Changes       :    none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetCalSessionObjByReqId(CAL_REQ_ID cal_req_id, CAL_SESSION **cal_session)
{
    STATUS ret_status = NOT_OK;
    USHORT obj_list_indx = 0;

    for(obj_list_indx = 0; obj_list_indx < CAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        if(cal_session_obj_list[obj_list_indx].req_id == cal_req_id)
        {
            *cal_session = &cal_session_obj_list[obj_list_indx];
            ret_status  = OK;
            break;
        }
    }

    if(OK != ret_status )
    {
        CAL_MSG((CORE_SEVERITY_CRITICAL,
                 INS_FILE_LINE,
                 "GetCalSessionObjByReqId",
                 "Session object not found cal_request_id %u", cal_req_id));

    }

    return ret_status ;
}


/******************************************************************************
 *
 *  Function Name : GetCalSessionObjByTimerId
 *  Description   : Gets cal session object by timer id
 *
 *  Params        : [IN]  ULONG cal_timer_id          timer id
 *                  [OUT] CAL_SESSION **cal_session   session object
 *  Changes       : none
 *  Returns       : STATUS OK     on success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS GetCalSessionObjByTimerId(ULONG cal_timer_id, CAL_SESSION **cal_session)
{
    STATUS ret_status = NOT_OK;
    USHORT obj_list_indx = 0;

    for(obj_list_indx = 0; obj_list_indx < CAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        if(cal_session_obj_list[obj_list_indx].cal_timer_id == cal_timer_id)
        {
            *cal_session = &cal_session_obj_list[obj_list_indx];
            ret_status  = OK;
            break;
        }
    }

    if(OK != ret_status )
    {
        CAL_MSG((CORE_SEVERITY_CRITICAL,
                 INS_FILE_LINE,
                 "GetCalSessionObjByTimerId",
                 "Session object not found cal_timer_id %u", cal_timer_id));

    }

    return ret_status ;
}

/******************************************************************************
 *
 *  Function Name : ReleaseCalSessionObj
 *  Description   : Releases cal session object
 *
 *  Params        : [IN] CAL_SESSION *cal_session_object
 *  Changes       : none
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
STATUS ReleaseCalSessionObj(CAL_SESSION *cal_session_object)
{
    UBYTE err = 0;

    OSSemPend(f_cal_sync_sem, 0, &err);

    ReleaseCalSessionSem(cal_session_object->cal_session_sem);

    /*ULive01730203*/	
    cal_session_object->cal_session_sem = NULL;  
    
    ClearCalInfoReq(&cal_session_object->cal_info_request);
        
    cal_session_object->bouquet_id = 0;
        
    cal_session_object->cmdc_req_handle = CMDC_API_INVALID_HANDLE;
        
    cal_session_object->prop_coll_handle = CMDC_API_INVALID_HANDLE;

    CAL_MSG_L2((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "ReleaseCalSessionObj",
              "object id = %d",
              cal_session_object->req_id));

    cal_session_object->req_id = (CAL_REQ_ID)0xffff;
    cal_session_object->in_use = FALSE;
    cal_session_object->cal_timer_id = INVALID_TIMER_ID;
    cal_session_object->cal_status = NOT_OK;
    cal_session_object->num_of_serv_acquired = 0;
    cal_session_object->is_bat_changed = FALSE;
    (void)OSSemPost(f_cal_sync_sem);

    return OK;
}


/******************************************************************************
 *
 *  Function Name : Cal_ReleaseCalSessionObjById
 *  Description   : Releases cal session object by session id
 *
 *  Params        : [IN] CAL_REQ_ID cal_req_id
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_ReleaseCalSessionObjById(CAL_REQ_ID cal_req_id)
{
    CAL_SESSION *cal_session = NULL;
    STATUS cal_status = NOT_OK;

    /* Get cal session object by erquest id */
    cal_status = GetCalSessionObjByReqId(cal_req_id, &cal_session);

    if(NULL != cal_session)
    {
        /* Clear timer with RTC if any, grid request would have set */
        if(cal_session->cal_timer_id != INVALID_TIMER_ID)
        {
            (void)TimerClearTimerEx(CAL_TASK, cal_session->cal_timer_id);
        }
        /* Release cal session object */
        ReleaseCalSessionObj(cal_session);

        cal_status = OK;
    }

    return cal_status;
}

/******************************************************************************
 *
 *  Function Name : Cal_SetSessionTimerId
 *  Description   : Sets timer id to cal session object
 *
 *  Params        : [IN] CAL_SESSION *cal_session
 *                  [IN] ULONG cal_timer_id
 *  Changes       : none
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
STATUS Cal_SetSessionTimerId(CAL_SESSION *cal_session, ULONG cal_timer_id)
{
    UBYTE err = 0;

    OSSemPend(f_cal_sync_sem, 0, &err);
    cal_session->cal_timer_id = cal_timer_id;
    (void)OSSemPost(f_cal_sync_sem);

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : GetCalRequestId
 *  Description   : This function gets a request id to identify the SI request
 *
 *  Parameters    : Input-  None
 *                  Output- request_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void GetCalRequestId(USHORT *request_id)
{
    static USHORT si_req_identifier = 1;

    /* Request message identifier used to
    track and match request/responses,
    value should be 0 - 32767 */
    if(si_req_identifier > CAL_SI_REQ_MAX_IDENTIFIER_VALUE)
    {
        si_req_identifier = 1;
    }
    *request_id = si_req_identifier++;
}

void Cal_UpdateResponseHandler(USHORT si_req_id)
{
    STATUS ret_status = NOT_OK;
    CAL_SESSION *cal_session = NULL;
    /*ULive01729047*/
    ret_status = GetCalSessionObjBySIReqId(si_req_id,&cal_session);
    if(ret_status == OK)
    {
        cal_session->cal_info_request.info_req.cmdc_req.grid_window_req.response_callback
            = SchCancel_response_callback;
    }
}


/*******************************************************************************
 *
 *  Function Name : IsServiceListAcquisitionInProgress
 *  Description   : This function returns cal_session corresponding to a service list
 *                        if there is an ongoing service list request
 *
 *  Parameters    : IN , CAL_SESSION *cal_session - cal_session of the current request which is yet
 *                        to be triggered
 *
 *  Changes       : In case there is an ongoing service list request , return corresponding cal_session
 *  Returns       : CAL_SESSION * corresponding to ongoing service list request, if any
 *
 ******************************************************************************/
CAL_SESSION *IsServiceListAcquisitionInProgress(CAL_SESSION *cal_session, CAL_REQ_TYPE cal_request_type)
{
	CAL_SESSION *cal_session_service_list = NULL;
    USHORT obj_list_indx = 0;
    UBYTE err = 0;

    OSSemPend(f_cal_sync_sem, 0, &err); /* When cal_session is being checked, no one else
                                                                           should be able to add another request */

    for(obj_list_indx = 0; obj_list_indx < CAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
    /* NOTE : 1) in_use needs to be checked as we are not clearing cal_session->cal_info_req in ReleaseCalSessionObj(), this
                        might cause some previous cal_session that was used for service_list request(but not active now) to be
                        returned by this function
                    2) This function checks if there is an ongoing service list request, other than the current one which is being requested
                        but not yet triggered.
    */
        if(	(cal_session_obj_list[obj_list_indx].in_use == TRUE) &&
			(cal_session->req_id != cal_session_obj_list[obj_list_indx].req_id) &&
			(cal_session_obj_list[obj_list_indx].cal_info_request.req_type == cal_request_type))
        {
            cal_session_service_list = &cal_session_obj_list[obj_list_indx];
            break;
        }
    }

    OSSemPost(f_cal_sync_sem);

    CAL_MSG((CORE_SEVERITY_CRITICAL,
             INS_FILE_LINE,
             "IsServiceListAcquisitionInProgress",
             "returns %s",
             (cal_session_service_list ? "TRUE" : "FALSE")));

    return cal_session_service_list;

}
#endif /* IP_CMDC_SI_CLIENT */
