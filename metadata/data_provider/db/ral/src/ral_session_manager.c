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
*  Task/Module Name : RAL
*  File Name        : ral_session_manager.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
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

#ifdef IP_REF_SI_CLIENT
/* ANSI includes */
#include <string.h>
#include <stdio.h>
#include "system_common.h"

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
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coretask.h"
#include "coredbg.h"
#include "rtc.h"
#include "mhcmwif.h"
#include "ca_core.h"
#include "dbmevent.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coreid.h"
#include "svmevent.h"
#include "mem_obj.h"
#include "dp_common.h"
#include "netutils.h"
#include "locator.h"
#include "service_common.h"

#include "db_client_api.h"
#include "event_internal.h"

#include "dp_api.h"
#include "service_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"

#include <systemutil_thread.h>
#include <systemstring.h>

/* Intramodule includes */
#include "ref_client_api.h"
#include "ral.h"

/* Session object pool */
static RAL_SESSION ral_session_obj_list[RAL_MAX_NUM_REQUESTS];

OS_EVENT *f_ral_sync_sem = NULL;

/* Session object semaphore pool */
static RAL_SESSION_SEM ral_session_sem_list[RAL_MAX_SIMUL_SYNC_REQS];


/* Function Prototypes */
static void CreateRalSessionSemaphores(void);
static OS_EVENT* RequestRalSessionSem(void);
static void ReleaseRalSessionSem(OS_EVENT* ral_session_sem);

/******************************************************************************
 *
 *  Function Name : CreateRalSessionSemaphores
 *  Description   : Creates ral session semaphore
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void CreateRalSessionSemaphores(void)
{
    USHORT sem_list_index = 0;

    for(sem_list_index = 0; sem_list_index < RAL_MAX_SIMUL_SYNC_REQS; sem_list_index++)
    {
        ral_session_sem_list[sem_list_index].in_use = FALSE;
        ral_session_sem_list[sem_list_index].ral_session_sem = OSSemCreate(0);
    }

    f_ral_sync_sem = OSSemCreate(1);
    return;
}

/******************************************************************************
 *
 *  Function Name : RequestRalSessionSem
 *  Description   : Gets ral session semaphore
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : OS_EVENT *ral_session_sem
 *
 ******************************************************************************/
static OS_EVENT* RequestRalSessionSem(void)
{
    OS_EVENT *ral_session_sem = NULL;
    USHORT sem_list_index = 0;

    for(sem_list_index = 0; sem_list_index < RAL_MAX_SIMUL_SYNC_REQS; sem_list_index++)
    {
        if(ral_session_sem_list[sem_list_index].in_use == FALSE)
        {
            ral_session_sem_list[sem_list_index].in_use = TRUE;
            ral_session_sem = ral_session_sem_list[sem_list_index].ral_session_sem;
            break;
        }
    }

    return ral_session_sem;
}


/******************************************************************************
 *
 *  Function Name : ReleaseRalSessionSem
 *  Description   : Release ral session semaphore
 *
 *  Params        : [IN] OS_EVENT* ral_session_sem
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void ReleaseRalSessionSem(OS_EVENT* ral_session_sem)
{
    USHORT sem_list_index = 0;

    for(sem_list_index = 0; sem_list_index < RAL_MAX_SIMUL_SYNC_REQS; sem_list_index++)
    {
        if(ral_session_sem_list[sem_list_index].ral_session_sem == ral_session_sem)
        {
            ral_session_sem_list[sem_list_index].in_use = FALSE;

            RAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReleaseRalSessionSem", "Releasing Semaphore %x", ral_session_sem));
         
            break;
        }
    }

    return;
}

/******************************************************************************
 *
 *  Function Name : InitRalSessionObj
 *  Description   : Initialise ral session object
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void InitRalSessionObj(void)
{
    USHORT obj_list_indx = 0;

    /* Create session semaphore */
    CreateRalSessionSemaphores();

    for(obj_list_indx = 0; obj_list_indx < RAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        ral_session_obj_list[obj_list_indx].in_use = FALSE;
        ral_session_obj_list[obj_list_indx].ral_timer_id = INVALID_TIMER_ID ;
        ral_session_obj_list[obj_list_indx].ral_status = NOT_OK;
        ral_session_obj_list[obj_list_indx].ral_session_sem = NULL;
        ral_session_obj_list[obj_list_indx].bouquet_id = 0;
        ral_session_obj_list[obj_list_indx].req_id = (RAL_REQ_ID)0xffff;
        ral_session_obj_list[obj_list_indx].ref_req_handle = 0xFFFFFFFF;
        ral_session_obj_list[obj_list_indx].is_bat_changed = FALSE;
        ral_session_obj_list[obj_list_indx].num_of_serv_acquired = 0;
        ClearRalInfoReq(&ral_session_obj_list[obj_list_indx].ral_info_request);     
    }
}

/******************************************************************************
 *
 *  Function Name : ClearRalInfoReq
 *  Description   :Clears ral info request structure members
 *
 *  Params        : RAL_INFO_REQ
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/    
void ClearRalInfoReq(RAL_INFO_REQ *ral_info_req)
{
    ral_info_req->callback = NULL;
    ral_info_req->ral_req_id = (RAL_REQ_ID)0xffff;
    ral_info_req->req_type = INVALID_REQ_TYPE;
    ral_info_req->is_synch_req = FALSE;
    (void)memset((void *)&ral_info_req->ral_get_service_list_req, 0, sizeof(ral_info_req->ral_get_service_list_req));
    ral_info_req->time_out = 0;
}

/******************************************************************************
 *
 *  Function Name : RequestRalSessionObj
 *  Description   : Gets ral session object
 *
 *  Params        : [IN] const RAL_INFO_REQ *ral_info_req,
 *                      [IN] RAL_SESSION **ral_session_obj,
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS RequestRalSessionObj(const RAL_INFO_REQ *ral_info_req,
                            RAL_SESSION **ral_session_obj)

{
    OS_EVENT *ral_session_sem = NULL;
    STATUS  ret_status = NOT_OK;
    USHORT obj_list_indx = 0;
    UBYTE err = 0;

    OSSemPend(f_ral_sync_sem, 0, &err);

    for(obj_list_indx = 0; obj_list_indx < RAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        if(FALSE == ral_session_obj_list[obj_list_indx].in_use)
        {
            ral_session_obj_list[obj_list_indx].in_use = TRUE;

            /* Get request identifier */
            GetRalRequestId((USHORT *)&ral_info_req->ral_req_id);
            (void)memcpy((void*)&ral_session_obj_list[obj_list_indx].ral_info_request,
                         (void*)ral_info_req,
                         sizeof(RAL_INFO_REQ));

            if(TRUE == ral_info_req->is_synch_req)
            {
                if(NULL != (ral_session_sem = RequestRalSessionSem()))
                {
                    ral_session_obj_list[obj_list_indx].ral_session_sem = ral_session_sem;
                    ret_status = OK;
                }
                else
                {
                    ral_session_obj_list[obj_list_indx].in_use = FALSE;

                    RAL_MSG((CORE_SEVERITY_CAUTION,
                             INS_FILE_LINE,
                             "RequestRalSessionObj",
                             "RequestRalSessionSem failed"));

                    continue;
                }
            }
            else
            {
                ret_status = OK;
            }

            ral_session_obj_list[obj_list_indx].req_id = ral_info_req->ral_req_id;

            (*ral_session_obj) = &ral_session_obj_list[obj_list_indx];
            break;
        }
    }

    OSSemPost(f_ral_sync_sem);

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetRalRequestId
 *  Description   : This function gets a request id to identify the SI request
 *
 *  Parameters    : Input-  None
 *                  Output- request_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void GetRalRequestId(USHORT *request_id)
{
    static USHORT si_req_identifier = 1;

    /* Request message identifier used to
    track and match request/responses,
    value should be 0 - 32767 */
    if(si_req_identifier > RAL_SI_REQ_MAX_IDENTIFIER_VALUE)
    {
        si_req_identifier = 1;
    }
    *request_id = si_req_identifier++;
}

/******************************************************************************
 *
 *  Function Name : ReleaseRalSessionObj
 *  Description   : Releases ral session object
 *
 *  Params        : [IN] RAL_SESSION *ral_session_object
 *  Changes       : none
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
STATUS ReleaseRalSessionObj(RAL_SESSION *ral_session_object)
{
    UBYTE err = 0;

    OSSemPend(f_ral_sync_sem, 0, &err);

    ReleaseRalSessionSem(ral_session_object->ral_session_sem);

    ral_session_object->ral_session_sem = NULL;  
    
    ClearRalInfoReq(&ral_session_object->ral_info_request);
        
    ral_session_object->bouquet_id = 0;
        
    ral_session_object->ref_req_handle = 0xFFFFFFFF;
        
    RAL_MSG_L2((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "ReleaseRalSessionObj",
              "object id = %d",
              ral_session_object->req_id));

    ral_session_object->req_id = (RAL_REQ_ID)0xffff;
    ral_session_object->in_use = FALSE;
    ral_session_object->ral_timer_id = INVALID_TIMER_ID;
    ral_session_object->ral_status = NOT_OK;
    ral_session_object->num_of_serv_acquired = 0;
    ral_session_object->is_bat_changed = FALSE;
    (void)OSSemPost(f_ral_sync_sem);

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : IsRalServiceListAcquisitionInProgress
 *  Description   : This function returns ral_session corresponding to a service list
 *                        if there is an ongoing service list request
 *
 *  Parameters    : IN , RAL_SESSION *ral_session - ral_session of the current request which is yet
 *                        to be triggered
 *
 *  Changes       : In case there is an ongoing service list request , return corresponding ral_session
 *  Returns       : RAL_SESSION * corresponding to ongoing service list request, if any
 *
 ******************************************************************************/
RAL_SESSION *IsRalServiceListAcquisitionInProgress(RAL_SESSION *ral_session, RAL_REQ_TYPE ral_request_type)
{
    RAL_SESSION *ral_session_service_list = NULL;
    USHORT obj_list_indx = 0;
    UBYTE err = 0;

    OSSemPend(f_ral_sync_sem, 0, &err); /* When ral_session is being checked, no one else
                                                                           should be able to add another request */

    for(obj_list_indx = 0; obj_list_indx < RAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
    /* NOTE : 1) in_use needs to be checked as we are not clearing ral_session->ral_info_req in ReleaseRalSessionObj(), this
                        might cause some previous ral_session that was used for service_list request(but not active now) to be
                        returned by this function
                    2) This function checks if there is an ongoing service list request, other than the current one which is being requested
                        but not yet triggered.
    */
        if( (ral_session_obj_list[obj_list_indx].in_use == TRUE) &&
            (ral_session->req_id != ral_session_obj_list[obj_list_indx].req_id) &&
            (ral_session_obj_list[obj_list_indx].ral_info_request.req_type == ral_request_type))
        {
            ral_session_service_list = &ral_session_obj_list[obj_list_indx];
            break;
        }
    }

    OSSemPost(f_ral_sync_sem);

    RAL_MSG((CORE_SEVERITY_CRITICAL,
             INS_FILE_LINE,
             "IsRalServiceListAcquisitionInProgress",
             "returns %s",
             (ral_session_service_list ? "TRUE" : "FALSE")));

    return ral_session_service_list;

}

/******************************************************************************
 *
 *  Function Name : GetRalSessionObjByReqId
 *  Description   : Gets ral session object by session id
 *
 *  Params        : [IN]  RAL_REQ_ID ral_req_id   session id
 *                  [OUT] RAL_SESSION **ral_session   session object
 *  Changes       :    none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetRalSessionObjByReqId(RAL_REQ_ID ral_req_id, RAL_SESSION **ral_session)
{
    STATUS ret_status = NOT_OK;
    USHORT obj_list_indx = 0;

    for(obj_list_indx = 0; obj_list_indx < RAL_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        if(ral_session_obj_list[obj_list_indx].req_id == ral_req_id)
        {
            *ral_session = &ral_session_obj_list[obj_list_indx];
            ret_status  = OK;
            break;
        }
    }

    if(OK != ret_status )
    {
        RAL_MSG((CORE_SEVERITY_CRITICAL,
                 INS_FILE_LINE,
                 "GetRalSessionObjByReqId",
                 "Session object not found ral_request_id %u", ral_req_id));

    }

    return ret_status ;
}

#endif /* IP_REF_SI_CLIENT */

