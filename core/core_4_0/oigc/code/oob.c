/*****************************************************************************
*  Copyright (c) 2008  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :Core 4.0
*  Task/Module Name    :OOB
*  File Name           :oob.c
*  Author              :Sharda B
*  Originated          :
*
*  Description         :OOB Interface Implementation
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifdef ENABLE_OOB_SUPPORT

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include"apiprov.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "coresock.h"
#include "coredbg.h"
#include"provmgr.h"
#include "cmi_cmm.h"

/* Intramodule includes */
#include "oob.h"
#include "oigint.h"
#include "oobint.h"

#define MAX_REQ_ID_VALUE     (32767)
#define MAX_SERVER_LIST_SIZE (5)

static OS_EVENT *f_oob_sync_sem;
static UBYTE active_server[OOB_NUM_SERVER_TYPES] = {0};
static UBYTE OobDataArray[OOB_PARTITION_SIZE];
static OOB_SERVER oob_server_list[OOB_MAX_REDUNDANT_SERVERS];
static OOB_SESSION oob_session_obj_list[OOB_MAX_NUM_REQUESTS];
static OOB_SESSION_SEM oob_session_sem_list[OOB_MAX_SIMUL_SYNC_REQS];
static USHORT oob_server_count;

OS_EVENT *OOB_EV_QUEUE;
PARTITION_TAG g_oob_mem_partition_tag;

static OOB_STATUS GetOobSessionObjByReqId(OOB_REQ_ID oob_req_id, OOB_SESSION **oob_session);
static OOB_STATUS OobSendServerStatusReq(OOB_SERVER *server_info, ULONG *req_id);
static OOB_STATUS OobUpdateServerStatus(UBYTE *server, USHORT port, OOB_SERVER_STATE server_state);
static void OobUpdateServerList();

static OOB_STATUS OobSendRequest(OOB_SESSION *oob_session);

static OOB_STATUS OobFrameRequest(OOB_SESSION *oob_session);

static OOB_STATUS OobFrameResponse(OOB_SESSION *oob_session);

static OOB_SERVER_STATE ServerStatus(UBYTE instance, OOB_SERVER*req_server_details);
static OOB_STATUS OobServerHealthCheck(OOB_SESSION *oob_session);
static OOB_STATUS OobCalculateResponseSize(OOB_SESSION *oob_session);

static void InitializeOobSessionObjects(void);

static OOB_STATUS RequestOobSessionObject(OOB_INFO_REQ *oob_info_req, MEMORY_TAG oob_info_resp_tag,
                                          OOB_SESSION **oob_session);
static void CreateOobSessionSemaphores(void);

static OS_EVENT* RequestOobSessionSem(void);

static OOB_STATUS OobFindServer(OOB_SESSION *oob_session, OOB_SERVER *oob_server);

static OOB_STATUS ReleaseOobSessionObject(OOB_SESSION *oob_session_object);

static void ReleaseOobSessionSem(OS_EVENT* oob_session_sem);

static void GetOOBRequestIdentifier(USHORT *request_id);

static STATUS OigIntPingCallback(OOB_STATUS oob_status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id);

static STATUS SendOIGFecmRequest(DVB_EVENT_REF *event_ref, USHORT *cas_id, ULONG *req_id);


/**************************************************************************************************
 *
 *  Function Name : OOB_InfoRequest
 *
 *  Description   : This function is used to post the OOB request to the OOB task
 *
 *
 *  Parameters    : Input/Output-   oob_info_req          : request details structure and
                                                            also contains response for synch req
 *                  Input/Output-   oob_info_resp_tag     : response buffer tag

 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                                 Succes
 *                  OOB_NOT_OK                             Failure
 *                  OOB_SERVER_NOT_AVAILABLE               No Active Server available
 *                  OOB_BAD_REQUEST                        bad request
 *                  OOB_MAX_SYNC_REQS_EXCEEDED             No of OOB req exceeded the max limit
 *                  OOB_RECV_TIMEDOUT                      timeout in receiving response for asynch req
 *                  OOB_NETWORK_CONNECTIVITY_LOST          Network Loss
 *                  OOB_OS_ERROR                           Failed to post the req to OOB_EV_QUEUE
 *                  OOB_MEMORY_ERROR                       Req Post to OOB task failed for lack of mamory
 **************************************************************************************************/
OOB_STATUS OOB_InfoRequest(OOB_INFO_REQ *oob_info_req, MEMORY_TAG oob_info_resp_tag)
{
    OOB_SESSION *oob_session_obj = NULL;
    PL_OOB_INFO_REQ pl_oob_info_req;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;
    UBYTE err;

    oob_status = RequestOobSessionObject(oob_info_req, oob_info_resp_tag, &oob_session_obj);

    if(OOB_OK == oob_status)
    {
        pl_oob_info_req.oob_req_id = oob_info_req->oob_req_id;

        status = OSQEasyPost((void *)&pl_oob_info_req,
                              sizeof(PL_OOB_INFO_REQ),
                              OOB_EV_QUEUE,
                              OSGetTaskID(),
                              OOB_TASK,
                              OOB_EV_INFO_REQ);

        if(OK == status)
        {
            if(TRUE == oob_info_req->synch)
            {
                OSSemPend(oob_session_obj->oob_session_sem, 0, &err);

                if(err != OS_NO_ERR)
                {
                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OOB_InfoRequest", \
                    "Failed to pend on the semaphore!!! with error = %d",err));

                    oob_status = OOB_OS_ERROR;
                }
                else
                {
                    oob_status = oob_session_obj->oob_req_status;
                }

               ReleaseOobSessionSem(oob_session_obj->oob_session_sem);

               ReleaseOobSessionObject(oob_session_obj);
            }
        }
        else
        {
            oob_status = OOB_OS_ERROR;

            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OOB_InfoRequest", \
                    "Failed while posting the event OOB_EV_INFO_REQ to the OOB task!!! \
                     with status = %d",status));
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OOB_InfoRequest", \
                "RequestOobSessionObject Failed!!! with status = %d",oob_status));
    }

    return(oob_status);
}

/****************************************************************************************
 *
 *  Function Name : OOB_CancelRequest
 *
 *  Description   : This function cancels an ongoing request & releases the corresponding
 *                  session object
 *
 *  Parameters    : Input-   request_id      :Req with this oob request id to be cancelled
 *  Returns       :
 *                  OOB_OK                                 Succes
 *                  OOB_NOT_OK                             Failure
 ****************************************************************************************/
OOB_STATUS OOB_CancelRequest(USHORT request_id)
{
    OOB_SERVER_PROTOCOL oob_server_protocol;
    OOB_SESSION *oob_session_object = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    USHORT trans_req_id;
    STATUS status = NOT_OK;

    oob_status = GetOobSessionObjByReqId(request_id, &oob_session_object);

    if(OOB_OK == oob_status)
    {
        trans_req_id = oob_session_object->oob_trans_req_id;
        oob_server_protocol = oob_session_object->oob_server_protocol;

        oob_status =  ReleaseOobSessionObject(oob_session_object);

        switch(oob_server_protocol)
        {
            case OOB_SERVER_OQTP_PROTOCOL:
                status = OQTPCancelRequest(trans_req_id);
                break;
            default:
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OOB_CancelRequest", \
                                    "ERR!!! - Invalid OOB protocol "));
                status = PROTOCOL_NOT_SUPPORTED;
                break;
        }
    }
    status = status;
    return oob_status;
}

/*******************************************************************************
 *
 *  Function Name : GetOOBRequestIdentifier
 *  Description   : This function gets a request id to identify the OOB request
 *
 *  Parameters    : Input-  None
 *                  Output- request_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

static void GetOOBRequestIdentifier(USHORT *request_id)
{
    static USHORT req_identifier = 1;

    /* Request message identifier used to
    track and match request/responses,
    value should be 0 - 32767 */
    if(req_identifier > MAX_REQ_ID_VALUE)
    {
        req_identifier = 1;
    }
    *request_id = req_identifier++;
}

/****************************************************************************************
 *
 *  Function Name : RequestOobSessionObject
 *
 *  Description   : This function allocates a session object & does basic initialization
 *                  to it
 *
 *  Parameters    : Input/Output-   oob_info_req          : request details structure, on
 *                                                          return the oob request id field
 *                                                          will be populated.
 *                  Input -         oob_info_resp_tag     : response buffer tag
 *                  Output -        oob_session           : oob session object
 *  Returns       :
 *                  OOB_OK                                 Succes
 *                  OOB_MEMORY_ERROR                       Failure
 *                  OOB_MAX_SYNC_REQS_EXCEEDED             No of Synch request exceeded Max
 ****************************************************************************************/
static OOB_STATUS RequestOobSessionObject(OOB_INFO_REQ *oob_info_req, MEMORY_TAG oob_info_resp_tag,
                                          OOB_SESSION **oob_session)
{
    OOB_STATUS oob_status = OOB_OK;
    MEMORY_TAG req_tag;
    OOB_INFO_REQ *req_mem_ptr = NULL;
    OS_EVENT *oob_session_sem = NULL;
    STATUS status = NOT_OK;
    USHORT obj_list_index = 0;
    UBYTE err;

    OSSemPend(f_oob_sync_sem, 0, &err);

    for(obj_list_index = 0; obj_list_index < OOB_MAX_NUM_REQUESTS; obj_list_index++)
    {
        if(oob_session_obj_list[obj_list_index].in_use == FALSE)
        {
            status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag, &req_tag,
                                                 NO_DISCARD, sizeof(OOB_INFO_REQ));

            if(OK == status)
            {
                status = CMIMemoryLockInPartition(g_oob_mem_partition_tag, req_tag,
                                                  (void **)&req_mem_ptr);

                if(OK == status)
                {
                    memcpy(req_mem_ptr, oob_info_req, sizeof(OOB_INFO_REQ));

                    status = CMIMemoryUnlockInPartition(g_oob_mem_partition_tag, req_tag);

                    if(OK == status)
                    {
                        if(oob_info_req->synch == TRUE)
                        {
                            if((oob_session_sem = RequestOobSessionSem()) != NULL)
                            {
                                oob_session_obj_list[obj_list_index].oob_session_sem = oob_session_sem;
                            }
                            else
                            {
                                oob_status = OOB_MAX_SYNC_REQS_EXCEEDED;

                                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RequestOobSessionObject", \
                                    "RequestOobSessionSem Failed!!! with status = %d",oob_status));
                            }
                        }
                        if(OOB_OK == oob_status)
                        {
                            oob_session_obj_list[obj_list_index].oob_server_protocol =
                                                             oob_info_req->oob_server_protocol;
                            oob_session_obj_list[obj_list_index].oob_info_req_tag = req_tag;
                            oob_session_obj_list[obj_list_index].oob_info_resp_tag = oob_info_resp_tag;
                            *oob_session = &oob_session_obj_list[obj_list_index];
                            oob_session_obj_list[obj_list_index].oob_req_id = oob_info_req->oob_req_id;
                            oob_session_obj_list[obj_list_index].in_use = TRUE;
                        }
                    }
                    else
                    {
                        oob_status = OOB_MEMORY_ERROR;

                        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RequestOobSessionObject", \
                                "CMIMemoryUnlockInPartition Failed!!! with status = %d",status));
                    }
                }
                else
                {
                    oob_status = OOB_MEMORY_ERROR;

                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RequestOobSessionObject", \
                            "CMIMemoryLockInPartition Failed!!! with status = %d",status));
                }
                if(oob_status != OOB_OK)
                {
                    /*Release memory*/
                    CMIMemoryReleaseInPartition(g_oob_mem_partition_tag, &req_tag);
                }
            }
            else
            {
                oob_status = OOB_MEMORY_ERROR;

                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RequestOobSessionObject", \
                    "CMIMemoryRequestInPartition Failed!!! with status = %d",status));
            }
            break;
        }
    }

    OSSemPost(f_oob_sync_sem);
    return oob_status;
}

/****************************************************************************************
 *
 *  Function Name : ReleaseOobSessionObject
 *
 *  Description   : This function releases all the memory associated with the sesssion
 *                  object passed and marks it as not in use.
 *
 *  Parameters    : Input -   oob_session_object          : The session object to be
 *                                                          released
 *  Returns       :
 *                  OOB_OK                                 Succes
 *                  OOB_MEMORY_ERROR                       Failure
 ***************************************************************************************/
static OOB_STATUS ReleaseOobSessionObject(OOB_SESSION *oob_session_object)
{
    OOB_STATUS oob_status = OOB_OK;
    STATUS status = OK;
    UBYTE err;

    OSSemPend(f_oob_sync_sem, 0, &err);

    if(oob_session_object->oob_file_name_tag != NULL)
    {
        if(oob_session_object->oob_file_name != NULL)
        {
            status = CMIMemoryUnlockInPartition(g_oob_mem_partition_tag,
                                                oob_session_object->oob_file_name_tag);
            oob_session_object->oob_file_name = NULL;
        }
        status = CMIMemoryReleaseInPartition(g_oob_mem_partition_tag,
                                             &oob_session_object->oob_file_name_tag);
        oob_session_object->oob_file_name_tag = NULL;
        oob_session_object->oob_file_name_len = 0;

        if(status != OK)
        {
            oob_status = OOB_MEMORY_ERROR;
        }
    }

    if(oob_session_object->oob_info_req_tag != NULL)
    {
        if(oob_session_object->oob_info_request != NULL)
        {
            status = CMIMemoryUnlockInPartition(g_oob_mem_partition_tag,
                                                oob_session_object->oob_info_req_tag);
            oob_session_object->oob_info_request = NULL;
        }
        status = CMIMemoryReleaseInPartition(g_oob_mem_partition_tag,
                                             &oob_session_object->oob_info_req_tag);
        oob_session_object->oob_info_req_tag = NULL;

        if(status != OK)
        {
            oob_status = OOB_MEMORY_ERROR;
        }
    }

    if(oob_session_object->oob_trans_resp_tag != NULL)
    {
        if(oob_session_object->oob_trans_resp != NULL)
        {
            status = CMIMemoryUnlockInPartition(g_oob_mem_partition_tag,
                                                oob_session_object->oob_trans_resp_tag);
            oob_session_object->oob_trans_resp = NULL;
        }
        status = CMIMemoryReleaseInPartition(g_oob_mem_partition_tag,
                                             &oob_session_object->oob_trans_resp_tag);
        oob_session_object->oob_trans_resp_tag = NULL;
        oob_session_object->oob_trans_resp_len = 0;

        if(status != OK)
        {
            oob_status = OOB_MEMORY_ERROR;
        }
    }

    oob_session_object->oob_trans_req_id = 0xFFFF;

    oob_session_object->oob_req_id = (OOB_REQ_ID)0xFFFF;

    strcpy((char *)oob_session_object->oob_server_ip, (const char*)"");

    oob_session_object->oob_server_port = 0;

    oob_session_object->oob_server_protocol = 0xFF;

    oob_session_object->oob_session_sem = NULL;

    oob_session_object->in_use = FALSE;

    OSSemPost(f_oob_sync_sem);

    return oob_status;

}

/****************************************************************************************
 *
 *  Function Name : RequestOobSessionSem
 *
 *  Description   : This function allocates a semaphore which would be used for synchronous
 *                  oob info requests
 *  Parameters    : I/O -   None
 *  Returns       : semaphore
 *
 ****************************************************************************************/
static OS_EVENT* RequestOobSessionSem(void)
{
    OS_EVENT *oob_session_sem = NULL;
    USHORT sem_list_index = 0;

    for(sem_list_index = 0; sem_list_index < OOB_MAX_SIMUL_SYNC_REQS; sem_list_index++)
    {
        if(oob_session_sem_list[sem_list_index].in_use == FALSE)
        {
            oob_session_sem_list[sem_list_index].in_use = TRUE;
            oob_session_sem = oob_session_sem_list[sem_list_index].oob_session_sem;
            break;
        }
    }

    return oob_session_sem;
}

/*********************************************************************************
 *
 *  Function Name : ReleaseOobSessionSem
 *
 *  Description   : This function releases a oob session semaphore
 *
 *  Parameter     : Input -     oob_session_sem     :The semaphore to be released
 *  Returns       : None
 *********************************************************************************/
static void ReleaseOobSessionSem(OS_EVENT* oob_session_sem)
{
    USHORT sem_list_index = 0;

    for(sem_list_index = 0; sem_list_index < OOB_MAX_SIMUL_SYNC_REQS; sem_list_index++)
    {
        if(oob_session_sem_list[sem_list_index].oob_session_sem == oob_session_sem)
        {
            oob_session_sem_list[sem_list_index].in_use = FALSE;
            break;
        }
    }

    return;
}

/*****************************************************************************
 *
 *  Function Name : CreateOobSessionSemaphores
 *
 *  Description   : This function creates the semaphores required for the
                    synchronous oob info requests
 ******************************************************************************/
static void CreateOobSessionSemaphores(void)
{
    USHORT sem_list_index = 0;

    for(sem_list_index = 0; sem_list_index < OOB_MAX_SIMUL_SYNC_REQS; sem_list_index++)
    {
        oob_session_sem_list[sem_list_index].in_use = FALSE;
        oob_session_sem_list[sem_list_index].oob_session_sem = OSSemCreate(0);
    }
    f_oob_sync_sem = OSSemCreate(1);
    return;
}

/******************************************************************************
 *
 *  Function Name : InitializeOobSessionObjects
 *
 *  Description   : This function initializes the oob session objects
 *
 *  Parameters    : I/O -   None
 *  Returns       : None
 ******************************************************************************/
static void InitializeOobSessionObjects(void)
{
    USHORT obj_list_index = 0;

    for(obj_list_index = 0; obj_list_index < OOB_MAX_NUM_REQUESTS; obj_list_index++)
    {
        oob_session_obj_list[obj_list_index].in_use = FALSE;
        oob_session_obj_list[obj_list_index].oob_file_name = NULL;
        oob_session_obj_list[obj_list_index].oob_file_name_len = 0;
        oob_session_obj_list[obj_list_index].oob_file_name_tag = NULL;
        oob_session_obj_list[obj_list_index].oob_info_request = NULL;
        oob_session_obj_list[obj_list_index].oob_info_req_tag = NULL;
        oob_session_obj_list[obj_list_index].oob_info_resp_tag = NULL;
        oob_session_obj_list[obj_list_index].oob_req_id = 0xFFFF;

        strcpy((char *)oob_session_obj_list[obj_list_index].oob_server_ip, (const char*)"");

        oob_session_obj_list[obj_list_index].oob_server_port = 0;
        oob_session_obj_list[obj_list_index].oob_server_protocol = (OOB_SERVER_PROTOCOL)0xFF;
        oob_session_obj_list[obj_list_index].oob_session_sem = NULL;
        oob_session_obj_list[obj_list_index].oob_trans_req_id = 0xFFFF;
        oob_session_obj_list[obj_list_index].oob_trans_resp = NULL;
        oob_session_obj_list[obj_list_index].oob_trans_resp_len = 0;
        oob_session_obj_list[obj_list_index].oob_trans_resp_tag = NULL;
    }
}

/****************************************************************************************
 *
 *  Function Name : GetOobSessionObjectByReqId
 *
 *  Description   : This function retrieves the oob session object given the oob request id
 *  Returns       :
 *                  OOB_OK                                 Succes
 *                  OOB_NOT_OK                             Failure
 ******************************************************************************************/
static OOB_STATUS GetOobSessionObjByReqId(OOB_REQ_ID oob_req_id, OOB_SESSION **oob_session)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    USHORT obj_list_index = 0;

    for(obj_list_index = 0; obj_list_index < OOB_MAX_NUM_REQUESTS; obj_list_index++)
    {
        if(oob_session_obj_list[obj_list_index].oob_req_id == oob_req_id)
        {
            *oob_session = &oob_session_obj_list[obj_list_index];

            oob_status = OOB_OK;
            break;
        }
    }
    return oob_status;
}

/****************************************************************************************
 *
 *  Function Name : GetOoobSessionObjectByTransId
 *
 *  Description   : This function retrieves the oob session object given the transport
                    request id and the oob server protocol
 *  Returns       :
 *                  OOB_OK                                 Succes
 *                  OOB_NOT_OK                             Failure
 ******************************************************************************************/
OOB_STATUS GetOobSessionObjByTransId(USHORT oob_trans_req_id,
                                     OOB_SERVER_PROTOCOL oob_server_protocol,
                                     OOB_SESSION **oob_session)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    USHORT obj_list_index = 0;

    for(obj_list_index = 0; obj_list_index < OOB_MAX_NUM_REQUESTS; obj_list_index++)
    {
        if(oob_session_obj_list[obj_list_index].oob_trans_req_id == oob_trans_req_id
            && oob_session_obj_list[obj_list_index].oob_server_protocol == oob_server_protocol)
        {
            *oob_session = &oob_session_obj_list[obj_list_index];

            oob_status = OOB_OK;
            break;
        }
    }

    return oob_status;
}

/****************************************************************************************
 *
 *  Function Name : GetOobReqIdByTransId
 *
 *  Description   :  This function retrieves the oob request id object given the transport
 *                   request id and the oob server protocol
 *  Returns       :
 *                  OOB_OK                                 Succes
 *                  OOB_NOT_OK                             Failure
 *
 ******************************************************************************************/
OOB_STATUS GetOobReqIdByTransId(USHORT oob_trans_req_id, OOB_SERVER_PROTOCOL oob_server_protocol,
                                        OOB_REQ_ID *oob_req_id)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    USHORT obj_list_index = 0;

    for(obj_list_index = 0; obj_list_index < OOB_MAX_NUM_REQUESTS; obj_list_index++)
    {
        if(oob_session_obj_list[obj_list_index].oob_trans_req_id == oob_trans_req_id
                    && oob_session_obj_list[obj_list_index].oob_server_protocol == oob_server_protocol)
        {
            *oob_req_id = oob_session_obj_list[obj_list_index].oob_req_id;

            oob_status = OOB_OK;
            break;
        }
    }

    return oob_status;
}

/*******************************************************************************
 *
 *  Function Name : OOBTask
 *  Description   : OOB task for sending request to OIG server
 *                  through oqtp client.
 *  Parameters    : void *pdata
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void OobTask(void *pdata)
{
    OSMsg *msg;
    PL_OOB_REQ_SYNC_RETURN ret_pl;
    STATUS partition_req_status;
    UBYTE err;

    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &err);

    InitializeOobSessionObjects();
    CreateOobSessionSemaphores();

    OSSemPost(task_sync_sem);

    partition_req_status = CMIPartitionRequest(&g_oob_mem_partition_tag, sizeof(OobDataArray),
                                               OobDataArray);

    /* loop around in task */
    for (;;)
    {
        /* get a message from the queue */
        msg = OSQPend(OOB_EV_QUEUE, 0, &err);

        /* check for NULL msg */
        if (msg != NULL)
        {
            switch (msg->msg_ev)
            {
                case OOB_EV_INFO_REQ:
                {
                    PL_OOB_INFO_REQ *pl_oob_req = NULL;
                    OOB_STATUS oob_status = OOB_NOT_OK;
                    OOB_SESSION *oob_session_obj = NULL;
                    STATUS status = NOT_OK;

                    pl_oob_req = (PL_OOB_INFO_REQ*)msg->msg_pl;
                    oob_status = GetOobSessionObjByReqId(pl_oob_req->oob_req_id, &oob_session_obj);

                    if(OOB_OK == oob_status)
                    {
                        if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag,
                                                              oob_session_obj->oob_info_req_tag,
                                                              (void **)&oob_session_obj->oob_info_request)) == OK)
                        {
                            oob_status = OobServerHealthCheck(oob_session_obj);

                            if(OOB_OK == oob_status)
                            {
                                oob_status = OobSendRequest(oob_session_obj);
                            }
                        }
                        else
                        {
                            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobTask", \
                                    "CMIMemoryLock Failed!!! with status = %d",status));
                            oob_status = OOB_MEMORY_ERROR;
                        }
                        if(OOB_OK != oob_status)
                        {
                            OobPostSendResultEvent(oob_session_obj->oob_req_id, oob_status,
                                                   oob_session_obj->oob_trans_resp,
                                                   oob_session_obj->oob_trans_resp_len);
                        }
                    }
                }
                break;

                case OOB_EV_RETRY_SEND:
                {
                    PL_OOB_RETRY_SEND *pld_oob_retry_send = NULL;
                    OOB_SESSION *oob_session_obj = NULL;
                    OOB_SERVER oob_server;
                    OOB_STATUS oob_status = OOB_OK;
                    STATUS status = NOT_OK;

                    pld_oob_retry_send = (PL_OOB_RETRY_SEND *)msg->msg_pl;

                    oob_status = GetOobSessionObjByReqId(pld_oob_retry_send->oob_req_id,
                                                         &oob_session_obj);

                    if(OOB_OK == oob_status)
                    {
                            if((pld_oob_retry_send->oob_req_status == OOB_RECV_TIMEDOUT)||
                                    (pld_oob_retry_send->oob_req_status == OOB_SERVER_NOT_AVAILABLE))
                            {
                                OobUpdateServerStatus(oob_session_obj->oob_server_ip,
                                                        oob_session_obj->oob_server_port,
                                                            OOB_SERVER_DOWN);

                                if((oob_session_obj->oob_info_request->info_req.oig_info_req.oig_api == OIG_API_IS_ALIVE)||
                                    (oob_session_obj->oob_info_request->info_req.oig_info_req.oig_api == OIG_API_GET_CONFIG_DOC))
                                {
                                    oob_status = OOB_NOT_OK;
                                }
                                else
                                {
                                    /*find another server*/
                                    oob_status = OobFindServer(oob_session_obj, &oob_server);

                                    /*updating session object with the newly found server*/
                                    if(OOB_OK == oob_status)
                                    {
                                        strcpy((char *)oob_session_obj->oob_server_ip,
                                            (const char*)oob_server.oob_server_details.oig_server_details.server);

                                        oob_session_obj->oob_server_port =
                                            oob_server.oob_server_details.oig_server_details.port;
                                    }
                                }
                            }
                    }
                    else
                    {
                        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobTask", \
                                "Cannot find the session object for this request id = %d", \
                                 pld_oob_retry_send->oob_req_id));
                    }

                    if(OOB_OK == oob_status)
                    {
                        status = OigSendRequest(FALSE, oob_session_obj->oob_file_name,
                                                            oob_session_obj->oob_file_name_len,
                                                            oob_session_obj->oob_trans_resp,
                                                            &oob_session_obj->oob_trans_resp_len,
                                                            &oob_server.oob_server_details.oig_server_details,
                                                            &oob_session_obj->oob_trans_req_id);
                        if(OK == status)
                        {
                            oob_session_obj->oob_trans_req_id = oob_session_obj->oob_trans_req_id;
                        }
                        else
                        {
                            oob_status = OOB_NOT_OK;
                        }
                    }
                    if(OOB_OK != oob_status)
                    {
                        OobPostSendResultEvent(oob_session_obj->oob_req_id,
                                               pld_oob_retry_send->oob_req_status,
                                               oob_session_obj->oob_trans_resp,
                                               oob_session_obj->oob_trans_resp_len);

                        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobTask", \
                            "Resending Request Failed!!! with status = %d",oob_status));
                    }
                }
                break;

                case OOB_EV_SEND_RESULT:
                {
                    OOB_INFO_REQ *oob_info_req = NULL;
                    PL_OOB_SEND_RESULT *pld_oob_send_result = NULL;
                    OOB_SESSION *oob_session_obj = NULL;
                    OOB_STATUS oob_status = OOB_OK;
                    pld_oob_send_result = (PL_OOB_SEND_RESULT *)msg->msg_pl;

                    oob_status = GetOobSessionObjByReqId(pld_oob_send_result->oob_req_id,
                                                         &oob_session_obj);
                    oob_info_req = oob_session_obj->oob_info_request;

                    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OobTask",
                                "session object for this request id = %d",
                                pld_oob_send_result->oob_req_id));

                    if(OOB_OK == oob_status)
                    {
                        if(OOB_OK == pld_oob_send_result->oob_req_status)
                        {
                            if(pld_oob_send_result->oob_resp_len > 0)
                            {
                                oob_session_obj->oob_trans_resp_len =
                                            pld_oob_send_result->oob_resp_len;

                                pld_oob_send_result->oob_req_status = oob_status = OobFrameResponse(oob_session_obj);
                                
                            }
                            else
                            {
                                OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OOBTask",
                                         "Response length Less than Zero"));

                                pld_oob_send_result->oob_req_status = oob_status = OOB_NOT_OK;
                            }
                        }
                        /* CQ 1148104, update oob_status in case of failure */
                        else
                        {
                            oob_status = pld_oob_send_result->oob_req_status;
                        }

                        OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OobTask",
                                " oob_status = %u and pld_oob_send_result->oob_req_status = %u",
                                oob_status,pld_oob_send_result->oob_req_status));

                        if((oob_info_req->synch == FALSE) && (oob_info_req->oob_callback != NULL))
                        {
                            oob_info_req->oob_callback(pld_oob_send_result->oob_req_status,
                                oob_session_obj->oob_info_resp_tag,
                                   oob_session_obj->oob_req_id);

                            ReleaseOobSessionObject(oob_session_obj);
                        }
                        else if(oob_info_req->synch == TRUE)
                        {
                            
                            /*  CQ 1266835, update oob_req_status to oob_status here, because
                                                OobFrameResponse may fail */
                            oob_session_obj->oob_req_status = oob_status;
                                   
                            OSSemPost(oob_session_obj->oob_session_sem);
                        }
                    }
                    else
                    {
                        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobTask", \
                                "Cannot find the session object for this request id = %d", \
                                pld_oob_send_result->oob_req_id));
                    }
                }
                break;

                case OOB_EV_UPDATE_SERVER_LIST:
                {
                    OobUpdateServerList();
                }
                break;

                default:
                    break;
            }

            if(msg->mailbox)
            {
                OSSyncResponse(&ret_pl, sizeof(ret_pl), msg->mailbox,
                                   OOB_TASK, 0, OOB_EV_INFO_REQ_RESPONSE, msg->mb_count);
            }
            OSFreeMsgBuffer(msg);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : OobCalculateResponseSize
 *  Description   : This function will calculate the max OOB response size
 *  Parameters    : i/p - oob_session_obj: request session structure
 *
 *  Changes       : None
 *  Returns       : OOB_STATUS - OOB_OK
                                 OOB_NOT_OK
 *
 ******************************************************************************/
static OOB_STATUS OobCalculateResponseSize(OOB_SESSION *oob_session_obj)
{
    OOB_STATUS oob_status = OOB_NOT_OK;

    switch(oob_session_obj->oob_info_request->oob_server_type)
    {
        case OOB_SERVER_TYPE_OIG:
            oob_session_obj->oob_trans_resp_len =
                OigCalculateResponseSize(oob_session_obj->oob_info_request->info_req.oig_info_req);
            break;

        default:
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobCalculateResponseSize", \
                    "ERR!!! - Invalid Server Type"));
            break;
    }
    if(oob_session_obj->oob_trans_resp_len > 0)
    {
        oob_status = OOB_OK;
    }
    return oob_status;
}

/*******************************************************************************
 *
 *  Function Name : OOBSendRequest
 *  Description   : This function will send request to OIG server depending on
                    Synch flag
 *  Parameters    : i/p - oob_session_obj: request session object
 *
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                                 Succes
 *                  OOB_NOT_OK                             Failure
 *                  OOB_SERVER_NOT_AVAILABLE               No Active Server available
 *                  OOB_BAD_REQUEST                        bad request
 *                  OOB_MAX_SYNC_REQS_EXCEEDED             No of OOB req exceeded the max limit
 *                  OOB_RECV_TIMEDOUT                      timeout in receiving response for asynch req
 *                  OOB_NETWORK_CONNECTIVITY_LOST          Network Loss
 *                  OOB_MEMORY_ERROR                       Req Post to OOB task failed for lack of mamory
 ******************************************************************************/
static OOB_STATUS OobSendRequest(OOB_SESSION *oob_session_obj)
{
    OOB_SERVER oob_server;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;

    oob_status = OobFrameRequest(oob_session_obj);

    if(OOB_OK == oob_status)
    {
        oob_status = OobCalculateResponseSize(oob_session_obj);

        if(OOB_OK == oob_status)
        {
            status = CMIMemoryRequestInPartition(g_oob_mem_partition_tag,
                                                 &oob_session_obj->oob_trans_resp_tag,
                                                 NO_DISCARD, oob_session_obj->oob_trans_resp_len);

            if(OK == status)
            {
                if((oob_status = OobFindServer(oob_session_obj, &oob_server)) == OOB_OK)
                {
                    if((status = CMIMemoryLockInPartition(g_oob_mem_partition_tag,
                                                          oob_session_obj->oob_trans_resp_tag,
                                                          (void **)&oob_session_obj->oob_trans_resp)) == OK)
                    {
                        switch(oob_session_obj->oob_info_request->oob_server_type)
                        {
                            case OOB_SERVER_TYPE_OIG:
                                {
                                    /*Copying the server details to the oob session details so that OOB would mark the server status as DOWN incase of timeout and
                                        hence wouldn't retry on the same server in case of oqtp timeout */

                                    memset(oob_session_obj->oob_server_ip, 0, OOB_MAX_SERV_STR_LEN);
                                    strncpy((char *)oob_session_obj->oob_server_ip, (char *)oob_server.oob_server_details.oig_server_details.server, (OOB_MAX_SERV_STR_LEN-1));
                                    oob_session_obj->oob_server_port = oob_server.oob_server_details.oig_server_details.port;

                                    oob_status = OigSendRequest(FALSE,oob_session_obj->oob_file_name,
                                                                oob_session_obj->oob_file_name_len,
                                                                oob_session_obj->oob_trans_resp,
                                                                &oob_session_obj->oob_trans_resp_len,
                                                                &oob_server.oob_server_details.oig_server_details,
                                                                &oob_session_obj->oob_trans_req_id);
                                }
                            break;

                            default:
                                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobSendReqAsync", \
                                        "INVALID SERVER TYPE!!! with oob_server_type = %d", \
                                        oob_session_obj->oob_info_request->oob_server_type));
                                break;
                        }
                    }
                    else
                    {
                        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobSendRequest", \
                                        "CMIMemoryLock Failed!!! with status = %d",status));
                        oob_status = OOB_MEMORY_ERROR;
                    }

                }
                else
                {
                     OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OOBSendReqAsync", \
                                    "OigSendRequest Failed with server status %d",oob_status));
                     oob_status = OOB_SERVER_NOT_AVAILABLE;
                }

            }
            else
            {
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobSendRequest", \
                    "CMIMemoryRequest Failed!!! with status = %d",status));

                oob_status = OOB_MEMORY_ERROR;
            }
        }
        else
        {
             OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobSendRequest", \
                    "OobCalculateResponseSize Failed!!! with status = %d",status));
        }
    }
    return(oob_status);
}

/*******************************************************************************
 *
 *  Function Name : OOBFrameRequest
 *  Description   : This function calls frame request api depending on req type
 *
 *  Parameters    : i/p - oob_session_obj: request session object
 *
 *  Changes       : none
 *  Returns       : OOB_STATUS - OOB_OK
                                 OOB_NOT_OK
 ******************************************************************************/
static OOB_STATUS OobFrameRequest(OOB_SESSION *oob_session_obj)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    OOB_INFO_REQ *oob_info_req = NULL;

    oob_info_req = oob_session_obj->oob_info_request;

    OOB_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"OobFrameRequest", \
         " oig api %d",oob_info_req->info_req.oig_info_req.oig_api));

    switch(oob_info_req->oob_server_type)
    {
        case OOB_SERVER_TYPE_OIG:
        {
            switch(oob_info_req->info_req.oig_info_req.oig_api)
            {

                case OIG_API_IS_ALIVE:
                    oob_status = OigFormatReqIsAlive(oob_info_req->info_req.oig_info_req.oig_req.is_alive_req,
                                                     oob_info_req->info_req.oig_info_req.oig_version,
                                                     &oob_session_obj->oob_file_name_tag,
                                                     &oob_session_obj->oob_file_name_len,
                                                     &oob_session_obj->oob_file_name);
                    break;

                case OIG_API_GET_CONFIG_DOC:
                    oob_status = OigFormatReqGetConfigDoc(oob_info_req->info_req.oig_info_req.oig_req.get_config_doc_req,
                                                          oob_info_req->info_req.oig_info_req.oig_version,
                                                          &oob_session_obj->oob_file_name_tag,
                                                          &oob_session_obj->oob_file_name_len,
                                                          &oob_session_obj->oob_file_name);
                    break;

                case OIG_SI_API_GET_GRID_INFO:
                    oob_status = OigFormatReqGetGridInfo(oob_info_req->info_req.oig_info_req.oig_req.get_grid_info_req,
                                                         oob_info_req->info_req.oig_info_req.oig_version,
                                                         &oob_session_obj->oob_file_name_tag,
                                                         &oob_session_obj->oob_file_name_len,
                                                         &oob_session_obj->oob_file_name);
                    break;

                case OIG_SI_API_GET_GRID_INFO_EX:
                    oob_status = OigFormatReqGetGridInfoEx(oob_info_req->info_req.oig_info_req.oig_req.get_grid_info_ex_req,
                                                           oob_info_req->info_req.oig_info_req.oig_version,
                                                           &oob_session_obj->oob_file_name_tag,
                                                           &oob_session_obj->oob_file_name_len,
                                                           &oob_session_obj->oob_file_name);

                    break;

                case OIG_SI_API_GET_EXT_EV_INFO:
                    oob_status = OigFormatReqGetExtEvInfo(oob_info_req->info_req.oig_info_req.oig_req.get_ext_event_info_req,
                                                          oob_info_req->info_req.oig_info_req.oig_version,
                                                          &oob_session_obj->oob_file_name_tag,
                                                          &oob_session_obj->oob_file_name_len,
                                                          &oob_session_obj->oob_file_name);
                    break;

                case OIG_SI_API_GET_EXT_EV_INFO_EX:
                    oob_status = OigFormatReqGetExtEvInfoEx(oob_info_req->info_req.oig_info_req.oig_req.get_ext_event_info_ex_req,
                                                            oob_info_req->info_req.oig_info_req.oig_version,
                                                            &oob_session_obj->oob_file_name_tag,
                                                            &oob_session_obj->oob_file_name_len,
                                                            &oob_session_obj->oob_file_name);
                    break;

                case OIG_SI_API_GET_FECM:
                    oob_status = OigFormatReqGetFecm(oob_info_req->info_req.oig_info_req.oig_req.get_fecm_req,
                                                     oob_info_req->info_req.oig_info_req.oig_version,
                                                     &oob_session_obj->oob_file_name_tag,
                                                     &oob_session_obj->oob_file_name_len,
                                                     &oob_session_obj->oob_file_name);
                    break;

                case OIG_SI_API_GET_FECM_EX:
                    oob_status = OigFormatReqGetExtFecm(oob_info_req->info_req.oig_info_req.oig_req.get_fecm_ext_req,
                                                          oob_info_req->info_req.oig_info_req.oig_version,
                                                          &oob_session_obj->oob_file_name_tag,
                                                          &oob_session_obj->oob_file_name_len,
                                                          &oob_session_obj->oob_file_name);
                    break;

                case OIG_SI_API_GET_EVENT_LIST:
                    oob_status = OigFormatReqEventList(oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req,
                                                       oob_info_req->info_req.oig_info_req.oig_version,
                                                       &oob_session_obj->oob_file_name_tag,
                                                       &oob_session_obj->oob_file_name_len,
                                                       &oob_session_obj->oob_file_name);
                    break;

                case OIG_SI_API_GET_GROUP_MEMBERS:
                    oob_status = OigFormatReqGetGroupMembers(oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req,
                                                         oob_info_req->info_req.oig_info_req.oig_version,
                                                         &oob_session_obj->oob_file_name_tag,
                                                         &oob_session_obj->oob_file_name_len,
                                                         &oob_session_obj->oob_file_name);
                    break;

                default:
                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobFrameRequest", \
                        "INVALID OIG REQUEST TYPE!!!"));
                    break;
            }
        }
        break;

        default:
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobFrameRequest", \
                    "INVALID SERVER TYPE!!! with oob_server_type = %d", \
                    oob_info_req->oob_server_type));
            break;
    }
    return oob_status;
}

/*******************************************************************************
 *
 *  Function Name : OobFrameResponse
 *  Description   : This function calls parse response api depending on req type
 *
 *  Parameters    : i/p - oob_session_obj: request session object
 *
 *  Changes       : none
 *  Returns       : OOB_STATUS - OOB_OK
                                 OOB_NOT_OK
 ******************************************************************************/
static OOB_STATUS OobFrameResponse(OOB_SESSION *oob_session_obj)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    OOB_INFO_REQ *oob_info_req = NULL;
    UBYTE num_of_events;

    oob_info_req = oob_session_obj->oob_info_request;

    switch(oob_info_req->oob_server_type)
    {
        case OOB_SERVER_TYPE_OIG:
        {
            switch(oob_info_req->info_req.oig_info_req.oig_api)
            {
                case OIG_API_IS_ALIVE:
                    oob_status = OigFormatResponseIsAlive(oob_session_obj->oob_info_resp_tag,
                                                          oob_session_obj->oob_trans_resp_tag,
                                                          oob_session_obj->oob_trans_resp_len);
                    break;
                case OIG_API_GET_CONFIG_DOC:
                    oob_status = OigFormatResponseConfigDoc(oob_session_obj->oob_info_resp_tag,
                                                            oob_session_obj->oob_trans_resp_tag,
                                                            oob_session_obj->oob_trans_resp_len);
                    break;
                case OIG_SI_API_GET_GRID_INFO:
                    oob_status = OigFormatResponseGridInfo(oob_session_obj->oob_info_resp_tag,
                                                           oob_session_obj->oob_trans_resp_tag,
                                                           oob_session_obj->oob_trans_resp_len,
                                                           oob_session_obj->oob_info_request->info_req.oig_info_req.oig_req.get_grid_info_req.max_events);
                    break;
                case OIG_SI_API_GET_GRID_INFO_EX:
                    oob_status = OigFormatResponseGridInfoEx(oob_session_obj->oob_info_resp_tag,
                                                             oob_session_obj->oob_trans_resp_tag,
                                                             oob_session_obj->oob_trans_resp_len,
                                                             oob_session_obj->oob_info_request->info_req.oig_info_req.oig_req.get_grid_info_ex_req.max_events,
                                                             oob_info_req);
                    break;
                case OIG_SI_API_GET_EXT_EV_INFO:
                    oob_status = OigFormatResponseExtEvInfo(oob_session_obj->oob_info_resp_tag,
                                                            oob_session_obj->oob_trans_resp_tag,
                                                            oob_session_obj->oob_trans_resp_len);
                    break;
                case OIG_SI_API_GET_EXT_EV_INFO_EX:
                    oob_status = OigFormatResponseExtEvInfoEx(oob_session_obj->oob_info_resp_tag,
                                                              oob_session_obj->oob_trans_resp_tag,
                                                              oob_session_obj->oob_trans_resp_len);
                    break;
                case OIG_SI_API_GET_FECM:
                    oob_status = OigFormatResponseFecm(oob_session_obj->oob_info_resp_tag,
                                                       oob_session_obj->oob_trans_resp_tag,
                                                       oob_session_obj->oob_trans_resp_len);
                    break;
                case OIG_SI_API_GET_FECM_EX:
                    OigFormatResponseExtFecm(oob_session_obj->oob_info_resp_tag,
                                             oob_session_obj->oob_trans_resp_tag,
                                             oob_session_obj->oob_trans_resp_len);
                    break;
                case OIG_SI_API_GET_EVENT_LIST:
                    num_of_events = oob_info_req->info_req.oig_info_req.oig_req.get_event_list_req.max_events;
                    oob_status = OigFormatResponseEventList(oob_session_obj->oob_info_resp_tag,
                                                            oob_session_obj->oob_trans_resp_tag,
                                                            oob_session_obj->oob_trans_resp_len,
                                                            num_of_events);
                    break;
                case OIG_SI_API_GET_GROUP_MEMBERS:
                    num_of_events = oob_info_req->info_req.oig_info_req.oig_req.get_group_members_req.count;

                    oob_status = OigFormatResponseGroupMembers(oob_session_obj->oob_info_resp_tag,
                                                           oob_session_obj->oob_trans_resp_tag,
                                                           oob_session_obj->oob_trans_resp_len,
                                                           num_of_events);
                    break;

                default:
                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobFrameResponse", \
                        "INVALID OIG RESPONSE TYPE!!!"));
                    break;
            }
        }
        break;
        default:
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OobFrameResponse", \
                    "INVALID SERVER TYPE!!! with oob_server_type = %d", \
                    oob_info_req->oob_server_type));
            break;
    }

    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OobFrameResponse", \
         " oob_status %d",oob_status));

    return oob_status;
}

/*****************************************************************************
 *
 *  Function Name : ServerStatus
 *
 *  Description   : This function is used to obtain the status of the OIG server
 *
 *
 *  Parameters    : Input-   instance                  : index in the server list
                                                         of which status is requested
 *                  Input-   req_server_details        : details of server type of
                                                         which status is requested
 *
 *  Changes       : None
 *  Returns       : OOB_SERVER_STATE
 *
 ******************************************************************************/
static OOB_SERVER_STATE ServerStatus(UBYTE instance, OOB_SERVER *req_server_details)
{
    OOB_SERVER_STATE server_state = OOB_SERVER_NOT_CONFIGURED;

    if( (oob_server_list[instance].oob_server_type == req_server_details->oob_server_type) &&
        (oob_server_list[instance].oob_server_details.oig_server_details.oig_protocol ==
          req_server_details->oob_server_details.oig_server_details.oig_protocol) &&
        (oob_server_list[instance].oob_server_details.oig_server_details.oig_version ==
          req_server_details->oob_server_details.oig_server_details.oig_version))
    {
        server_state = oob_server_list[instance].state;
    }
    return server_state;
}

/*****************************************************************************
 *
 *  Function Name : OOBServerHealthCheck
 *
 *  Description   : This function checks  if any OIG server is active
 *                  to send SI request else sends ping request
 *
 *  Parameters    : Input-   oob_session_obj       : request session object
 *
 *  Changes       : None
 *  Returns       : OOB_OK
 *                  OOB_SERVER_NOT_AVAILABLE
 ******************************************************************************/
static OOB_STATUS OobServerHealthCheck(OOB_SESSION *oob_session_obj)
{
    OOB_SERVER_STATE server_status;
    OOB_STATUS oob_status = OOB_SERVER_NOT_AVAILABLE;
    OOB_SERVER req_server_details;
    OOB_INFO_REQ *oob_info_req = NULL;
    UBYTE server_list_index;

    oob_info_req = oob_session_obj->oob_info_request;

    req_server_details.oob_server_type = oob_info_req->oob_server_type;

    if(OOB_SERVER_TYPE_OIG == oob_info_req->oob_server_type)
    {
        /*These two requests sent to specific server so no need to find server from the list */
        if((oob_info_req->info_req.oig_info_req.oig_api == OIG_API_IS_ALIVE)
                                 || (oob_info_req->info_req.oig_info_req.oig_api == OIG_API_GET_CONFIG_DOC))
        {
            oob_status = OOB_OK;
        }
        else
        {
            req_server_details.oob_server_details.oig_server_details.oig_protocol
                                     = oob_info_req->oob_server_protocol;
            req_server_details.oob_server_details.oig_server_details.oig_version
                                     = oob_info_req->info_req.oig_info_req.oig_version;
        }
    }
    if(OOB_OK != oob_status)
    {
        for(server_list_index = 0; server_list_index < oob_server_count; server_list_index++)
        {
            if((server_status = ServerStatus(server_list_index, &req_server_details)) == OOB_SERVER_OK)
            {
                oob_status = OOB_OK;
            }
            else if(OOB_SERVER_DOWN == server_status)
            {
                oob_server_list[server_list_index].request_count++;

                if(oob_server_list[server_list_index].request_count == 1)
                {
                    oob_server_list[server_list_index].flag_ping_sent = TRUE;
                    OobSendServerStatusReq(&oob_server_list[server_list_index], NULL);
                    /*
                    * ping the active server if it is down
                    * after a number of requests from the EPG
                    */
                }
                if(oob_server_list[server_list_index].request_count > MAX_REQUESTS_BETWEEN_RECOVERY)
                {
                    oob_server_list[server_list_index].request_count = 0;
                }
            }
        }

        /* if all servers are down then ping immediately, to minimise the time needed
        * to detect recovery.
        */
        if (OOB_SERVER_NOT_AVAILABLE == oob_status)
        {
            OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OOBServerHealthCheck", \
                     "ON_DEMAND_SERVERS_NOT_AVAILABLE"));

            for(server_list_index = 0; server_list_index < oob_server_count; server_list_index++)
            {
                if(oob_server_list[server_list_index].flag_ping_sent == FALSE)
                {
                    oob_server_list[server_list_index].flag_ping_sent = TRUE;
                    OobSendServerStatusReq(&oob_server_list[server_list_index], NULL);
                }
            }
        }
    }
    return oob_status;
}

/*****************************************************************************
 *
 *  Function Name : OOBFindServer
 *
 *  Description   : This function finds the OIG server which is active to
 *                  which SI request can be sent while in case of IsAlive and
 *                  Config doc Req,it sends to the server specified in the
 *                  request
 *  Parameters    : input - oob_session_obj: request session object
 *                  Output- oob_server     : server details to which req be sent
 *  Changes       : None
 *  Returns       : OOB_OK
 *                  OOB_NOT_OK
 *                  OOB_SERVER_NOT_AVAILABLE
 ******************************************************************************/
static OOB_STATUS OobFindServer(OOB_SESSION *oob_session_obj, OOB_SERVER *oob_server)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    OOB_INFO_REQ *oob_info_req = NULL;
    OOB_SERVER req_server_details;
    ULONG ip_addr = 0;
    struct hostent *host_entry = NULL;
    struct in_addr  inAddr;
    USHORT entry_server = 0xFFFF;
    UBYTE active_oob_server = 0;

    oob_info_req = oob_session_obj->oob_info_request;

    req_server_details.oob_server_type = oob_info_req->oob_server_type;

    if((oob_info_req->oob_server_type == OOB_SERVER_TYPE_OIG)&&
        ((oob_info_req->info_req.oig_info_req.oig_api == OIG_API_IS_ALIVE)
            ||(oob_info_req->info_req.oig_info_req.oig_api == OIG_API_GET_CONFIG_DOC)))
    {
        oob_server->oob_server_type = OOB_SERVER_TYPE_OIG;

        if(oob_info_req->info_req.oig_info_req.oig_api == OIG_API_IS_ALIVE)
        {
            host_entry = (struct hostent *)gethostbyname((char *)(oob_info_req->info_req.oig_info_req.oig_req.is_alive_req.server));
        }
        else if(oob_info_req->info_req.oig_info_req.oig_api == OIG_API_GET_CONFIG_DOC)
        {
            host_entry = (struct hostent *)gethostbyname((char *)(oob_info_req->info_req.oig_info_req.oig_req.get_config_doc_req.server));
        }
        /* check whether gethostbyname is successful if it is then we need to copy the adress information.*/
        if(host_entry != NULL)
        {
            if(host_entry->h_addrtype == AF_INET)
            {
                ip_addr = (host_entry->ip_addr.s_un.s_addr);
                inAddr.s_addr = ip_addr;
                strcpy((char *)oob_server->oob_server_details.oig_server_details.server, (const char*)inet_ntoa(inAddr));

                oob_server->oob_server_details.oig_server_details.oig_protocol =
                                    oob_info_req->oob_server_protocol;
                oob_server->oob_server_details.oig_server_details.oig_version =
                                    oob_info_req->info_req.oig_info_req.oig_version;
                if(oob_info_req->info_req.oig_info_req.oig_api == OIG_API_IS_ALIVE)
                {
                    oob_server->oob_server_details.oig_server_details.port =
                                        oob_info_req->info_req.oig_info_req.oig_req.is_alive_req.port;
                    oob_server->oob_server_details.oig_server_details.timeout =
                                        oob_info_req->info_req.oig_info_req.oig_req.is_alive_req.timeout;
                    oob_server->oob_server_details.oig_server_details.retries =
                                        oob_info_req->info_req.oig_info_req.oig_req.is_alive_req.retries;
                }
                else if(oob_info_req->info_req.oig_info_req.oig_api == OIG_API_GET_CONFIG_DOC)
                {
                    oob_server->oob_server_details.oig_server_details.port =
                                        oob_info_req->info_req.oig_info_req.oig_req.get_config_doc_req.port;
                    oob_server->oob_server_details.oig_server_details.timeout =
                                        oob_info_req->info_req.oig_info_req.oig_req.get_config_doc_req.timeout;
                    oob_server->oob_server_details.oig_server_details.retries =
                                        oob_info_req->info_req.oig_info_req.oig_req.get_config_doc_req.retries;
                }
                oob_status = OOB_OK;
            }
            else if(host_entry->h_addrtype == AF_INET6)
            {
                 OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OOBFindServer", \
                        "ERROR Not Implemented for IPv6 address format"));
            }
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OOBFindServer", \
                        "ERROR Not able to get the host entry for the name"));
        }
    }
    else
    {
        req_server_details.oob_server_details.oig_server_details.oig_protocol
                                     = oob_info_req->oob_server_protocol;
        req_server_details.oob_server_details.oig_server_details.oig_version
                                     = oob_info_req->info_req.oig_info_req.oig_version;
        while((oob_status != OOB_SERVER_NOT_AVAILABLE) && (oob_status != OOB_OK))
        {
            if(entry_server == 0xFFFF)
            {
                active_oob_server = entry_server = active_server[oob_info_req->oob_server_type];
            }
            if(ServerStatus(active_oob_server, &req_server_details) == OOB_SERVER_OK)
            {
                memcpy((void*)oob_server, (void*)&oob_server_list[active_oob_server],
                       sizeof(OOB_SERVER));
                oob_status = OOB_OK;
            }

            active_oob_server++;

            if(active_oob_server >= oob_server_count)
            {
                active_oob_server = 0;
            }

            if(oob_status != OOB_OK)
            {
                if(active_oob_server == entry_server)
                {
                    oob_status = OOB_SERVER_NOT_AVAILABLE;
                }
            }
        }

        active_server[oob_info_req->oob_server_type] = active_oob_server;
    }
    return oob_status;
}


/*****************************************************************************
 *
 *  Function Name : OOBUpdateServerStatus
 *
 *  Description   : This function updates OIG server status in oob_server_list
 *
 *
 *  Parameters    : Input-   server         : server addr of which status is updated
 *                  Input-   port           : server port of which status is updated
 *                  Input-  server_state    : state to which the OIG server be updated

 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                      Successfully Updated the server state.
 *                  OOB_NOT_OK                  Could not find the server.
 *
 ******************************************************************************/
static OOB_STATUS OobUpdateServerStatus(UBYTE *server, USHORT port, OOB_SERVER_STATE server_state)
{
    OOB_STATUS oob_status = OOB_NOT_OK;
    UBYTE instance;

    for(instance = 0; instance < oob_server_count; instance++)
    {
        if((strcmp((const char *)oob_server_list[instance].oob_server_details.oig_server_details.server, (const char *)server) == 0)
             && (oob_server_list[instance].oob_server_details.oig_server_details.port == port))
        {
            oob_server_list[instance].state = server_state;
            oob_server_list[instance].flag_ping_sent = FALSE;
            if(oob_server_list[instance].state == OOB_SERVER_OK)
            {
                /* we've tried pinging this server so reset request count */

                oob_server_list[instance].request_count = 0;
            }
            oob_status = OOB_OK;
        }
    }
    return oob_status;
}

/************************************************************************************
 *
 *  Function Name : OOB_UpdateServerList
 *
 *  Description   : This function post an event to OOB task to update the server list
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ************************************************************************************/

void OOB_UpdateServerList()
{
    OSQEasyPost(NULL, 0, OOB_EV_QUEUE, OSGetTaskID(), OOB_TASK, OOB_EV_UPDATE_SERVER_LIST);
}

/*****************************************************************************
 *
 *  Function Name : OobUpdateServerList
 *
 *  Description   : This function updates the oob server list
 *
 *  Parameters    : None
 *  Changes       : oob_server_list
 *  Returns       : None
 *
 ******************************************************************************/

static void OobUpdateServerList()
{
    PRIV_PROV_SERVER_INFO_LIST priv_prov_info_list;
    PRIV_PROV_SERVER_INFO  priv_prov_server_info[5];
    USHORT server_list_index;
    STATUS status = STATUS_PROV_OVERFLOW;

    priv_prov_info_list.oct_server_info = priv_prov_server_info;
    priv_prov_info_list.size = MAX_SERVER_LIST_SIZE;
    priv_prov_info_list.index = 0;

    oob_server_count = 0;

    while((status == STATUS_PROV_OVERFLOW) && (oob_server_count < OOB_MAX_REDUNDANT_SERVERS))
    {
        if(((status = GetProvisionInformation(PRIV_OIG_INFO, &priv_prov_info_list, TRUE)) == OK)
             || (status == STATUS_PROV_OVERFLOW))
        {
            server_list_index = 0;
            for(; server_list_index < priv_prov_info_list.size; server_list_index++)
            {
                oob_server_list[oob_server_count].oob_server_type = OOB_SERVER_TYPE_OIG;

                oob_server_list[oob_server_count].oob_server_details.oig_server_details.oig_version = OIG1;

                /*TBD-need to check the protocol string from the provisionin mgrand update the protocol field*/

                oob_server_list[oob_server_count].oob_server_details.oig_server_details.oig_protocol
                                                                         = OOB_SERVER_TFTP_PROTOCOL;

                oob_server_list[oob_server_count].oob_server_details.oig_server_details.port
                                               = atoi(priv_prov_info_list.oct_server_info[server_list_index].port);
                oob_server_list[oob_server_count].oob_server_details.oig_server_details.timeout
                                               = priv_prov_info_list.oct_server_info[server_list_index].timeout;

                oob_server_list[oob_server_count].oob_server_details.oig_server_details.retries
                                               = priv_prov_info_list.oct_server_info[server_list_index].retries;

                strcpy((char *)oob_server_list[oob_server_count].oob_server_details.oig_server_details.server,
                        (const char*)priv_prov_info_list.oct_server_info[server_list_index].server);

                oob_server_list[oob_server_count].state = OOB_SERVER_OK;
                oob_server_count++;
            }
        }
    }

    status = STATUS_PROV_OVERFLOW;

    priv_prov_info_list.size = MAX_SERVER_LIST_SIZE;
    priv_prov_info_list.index = 0;

    while(status == STATUS_PROV_OVERFLOW && oob_server_count < OOB_MAX_REDUNDANT_SERVERS)
    {
        if(((status = GetProvisionInformation(PRIV_OQTP_INFO, &priv_prov_info_list, TRUE)) == OK)|| (status == STATUS_PROV_OVERFLOW))
        {
            server_list_index = 0;
            for(; server_list_index < priv_prov_info_list.size; server_list_index++)
            {
                if((strcmp((const char *)priv_prov_info_list.oct_server_info[server_list_index].parameter, (const char *)"//SI/") == 0))
                {
                    oob_server_list[oob_server_count].oob_server_type = OOB_SERVER_TYPE_OIG;

                    oob_server_list[oob_server_count].oob_server_details.oig_server_details.oig_version = OIG2;

                    /*TBD-need to check the protocol string from the provisionin mgrand update the protocol field*/

                    oob_server_list[oob_server_count].oob_server_details.oig_server_details.oig_protocol
                                                                             = OOB_SERVER_OQTP_PROTOCOL;

                    oob_server_list[oob_server_count].oob_server_details.oig_server_details.port
                                               = atoi(priv_prov_info_list.oct_server_info[server_list_index].port);

                    oob_server_list[oob_server_count].oob_server_details.oig_server_details.timeout
                                               = priv_prov_info_list.oct_server_info[server_list_index].timeout;

                    oob_server_list[oob_server_count].oob_server_details.oig_server_details.retries
                                               = priv_prov_info_list.oct_server_info[server_list_index].retries;

                    strcpy((char *)oob_server_list[oob_server_count].oob_server_details.oig_server_details.server,
                           (const char *)priv_prov_info_list.oct_server_info[server_list_index].server);

                    oob_server_list[oob_server_count].state = OOB_SERVER_OK;

                    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OOBUpdateServerList", \
                            "oob_server_count %d  port %d, timeout %d, retries %d, server ip %s",oob_server_count, \
                            oob_server_list[oob_server_count].oob_server_details.oig_server_details.port, \
                            oob_server_list[oob_server_count].oob_server_details.oig_server_details.timeout, \
                            oob_server_list[oob_server_count].oob_server_details.oig_server_details.retries, \
                    oob_server_list[oob_server_count].oob_server_details.oig_server_details.server));

                    oob_server_count++;
                }
            }
        }
    }
}

/*****************************************************************************
 *
 *  Function Name : OIGIntPingCallback
 *
 *  Description   : This function is called as a CallBack when OIG response
 *                  comes for IsAlive request.
 *
 *  Parameters    : Input-   oob_status       : oig response status
 *                  Input-   resp_tag         : memory tag pointing to the
 *                                              response buffer
 *                  Input-   req_id           : request id to identify the oob
 *                                              asynch request
 *  Changes       : None
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS OigIntPingCallback(OOB_STATUS oob_status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id)
{
    OIG_IS_ALIVE_RES *oig_is_alive_res = NULL;
    STATUS status = NOT_OK;

    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OobPingCallback()", \
            "error_code: %d resp_tag: %d req_id: %d ",oob_status, resp_tag, req_id));

    if(OOB_OK == oob_status)
    {
        status = CMIMemoryLock(resp_tag,(void**)&oig_is_alive_res);

        if(OK == status)
        {
            if(oig_is_alive_res->server_status != SERVER_STATUS_READY)
            {
                OobUpdateServerStatus(oig_is_alive_res->server_addr, oig_is_alive_res->port,
                                      OOB_SERVER_DOWN);
            }
            else
            {
                OobUpdateServerStatus(oig_is_alive_res->server_addr, oig_is_alive_res->port,
                                      OOB_SERVER_OK);
            }

            CMIMemoryUnlock(resp_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigIntPingCallback", \
                    "CMIMemoryLock Failed!!! with status = %d",status));
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OigIntPingCallback", \
                "Ping Request Status is NOT_OK"));
    }
    CMIMemoryRelease(&resp_tag);

    return OK;
}


/*****************************************************************************
 *
 *  Function Name : OOBSendServerStatusReq
 *
 *  Description   : This function sends IsAlive/Ping req to OIG server
 *
 *  Parameters    : Input-   server_info               : server details to which request be sent
 *                  Output-  req_id                    : req_id generated used to identify
 *                                                       the request when response from OIG
 *                                                       comes
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                             Success.
 *                  OOB_MEMORY_ERROR                   Memory could not be allocated.
 *                  OOB_SERVER_NOT_AVAILABLE           Server for which status is requested is
 *                                                         not present in the server list
 *                  OOB_OS_ERROR                       Failed to post the req to OOB_EV_QUEUE
 *                  OOB_NOT_OK                         Failure
 ******************************************************************************/
static OOB_STATUS OobSendServerStatusReq(OOB_SERVER *server_info, ULONG *req_id)
{
    OOB_INFO_REQ oob_info_req;
    ULONG response_size = 0;
    OIG_IS_ALIVE_RES *oig_is_alive_res = NULL;
    MEMORY_TAG is_alive_resp_tag;
    OIG_SERVER_DETAILS *oig_server_details = NULL;
    OOB_STATUS oob_status = OOB_NOT_OK;
    STATUS status = NOT_OK;

    if(server_info->oob_server_type == OOB_SERVER_TYPE_OIG)
    {
        oig_server_details
              = (OIG_SERVER_DETAILS*)&server_info->oob_server_details.oig_server_details;
        oob_info_req.synch = FALSE;
        oob_info_req.oob_callback = OigIntPingCallback;
        oob_info_req.info_req.oig_info_req.oig_api = OIG_API_IS_ALIVE;
        oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.data[0] = 'A';
        oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.data[1] = 'B';
        oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.data[2] = 'C';
        oob_info_req.oob_server_type = server_info->oob_server_type;
        oob_info_req.info_req.oig_info_req.oig_version = oig_server_details->oig_version;
        oob_info_req.oob_server_protocol = oig_server_details->oig_protocol;
        oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.port = oig_server_details->port;

        oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.timeout
                                         = ((oig_server_details->timeout)*500);
        oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.retries
                                         = oig_server_details->retries;
        strcpy((char *)oob_info_req.info_req.oig_info_req.oig_req.is_alive_req.server,
               (const char *)oig_server_details->server);

        response_size = OigCalculateResponseSize(oob_info_req.info_req.oig_info_req);
    }

    status = CMIMemoryRequest(&is_alive_resp_tag, NO_DISCARD, response_size);


    if(OK == status)
    {
        GetSIRequestIdentifier(&oob_info_req.oob_req_id);

        oob_status = OOB_InfoRequest(&oob_info_req, is_alive_resp_tag);

        if(OOB_OK == oob_status)
        {
            status = CMIMemoryLock(is_alive_resp_tag,
                                              (void**)&oig_is_alive_res);

            strcpy((char *)oig_is_alive_res->server_addr, (const char *)oig_server_details->server);
            oig_is_alive_res->port = oig_server_details->port;

            CMIMemoryUnlock(is_alive_resp_tag);

            if(req_id != NULL)
            {
               *req_id = oob_info_req.oob_req_id;
            }
        }
        else
        {
            CMIMemoryRelease(&is_alive_resp_tag);
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OOBSendServerStatusReq", \
                "CMIMemoryRequest Failed!!! with status = %d",status));
        oob_status = OOB_MEMORY_ERROR;

    }

    return(oob_status);
}

/*****************************************************************************
 *
 *  Function Name : OobPostSendResultEvent
 *
 *  Description   : This function posts sends the event OOB_EV_SEND_RESULT to
                    the OOB task.
 *
 *  Parameters    : Input -  oob_req_id                : OOB Request id
 *                  Input -  oob_req_status            : OOB request status
 *                  Input -  oob_resp                  : OOB response buffer
 *                  Input -  oob_resp_len              : OOB response size

 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                                     Success.
 *                  OOB_OS_ERROR                               On failure to post the
 *                                                             event.
 ******************************************************************************/
OOB_STATUS OobPostSendResultEvent(OOB_REQ_ID oob_req_id, OOB_STATUS oob_req_status,
                                UBYTE *oob_trans_resp, ULONG oob_trans_resp_len)
{
    PL_OOB_SEND_RESULT pl_oob_send_result;
    OOB_STATUS oob_status = OOB_OS_ERROR;
    USHORT status  = NOT_OK;

    pl_oob_send_result.oob_req_id = oob_req_id;
    pl_oob_send_result.oob_req_status = oob_req_status;
    pl_oob_send_result.oob_resp = oob_trans_resp;
    pl_oob_send_result.oob_resp_len = oob_trans_resp_len;
    status = OSQEasyPost((void *)&pl_oob_send_result, sizeof(PL_OOB_SEND_RESULT), OOB_EV_QUEUE,
                                OSGetTaskID(), OOB_TASK, OOB_EV_SEND_RESULT);
    if(OK == status)
    {
        oob_status = OOB_OK;
    }

    return oob_status;
}

/*****************************************************************************
 *
 *  Function Name : OobPostSendRetryEvent
 *
 *  Description   : This function posts sends the event OOB_EV_RETRY_SEND to
                    the OOB task.
 *
 *  Parameters    : Input -  oob_req_id                : OOB Request id
 *                  Input -  oob_req_status            : OOB request status
 *
 *  Changes       : None
 *  Returns       :
 *                  OOB_OK                                     Success.
 *                  OOB_OS_ERROR                               On failure to post the
 *                                                             event.
 ******************************************************************************/
OOB_STATUS OobPostSendRetryEvent(OOB_REQ_ID oob_req_id, OOB_STATUS oob_req_status)
{
    PL_OOB_RETRY_SEND pl_oob_retry_send;
    OOB_STATUS oob_status = OOB_OS_ERROR;
    USHORT status  = NOT_OK;

    pl_oob_retry_send.oob_req_id = oob_req_id;
    pl_oob_retry_send.oob_req_status = oob_req_status;

    status = OSQEasyPost(&pl_oob_retry_send, sizeof(PL_OOB_RETRY_SEND), OOB_EV_QUEUE,
                                OSGetTaskID(), OOB_TASK, OOB_EV_RETRY_SEND);
    if(OK == status)
    {
        oob_status = OOB_OK;
    }

    return oob_status;
}


/*******************************************************************************
 *  Function Name : SendOIGFecmRequest
 *  Description   : Requests OOB module for FECM data
 *
 *  Parameters    : [In] DVB_EVENT_REF *event_ref
 *                  [In] USHORT *cas_id
 *                    [Out] ULONG *req_id        unique id generated for each oob request
 *
 *  Returns       : Status
 ******************************************************************************/
static STATUS SendOIGFecmRequest(DVB_EVENT_REF *event_ref, USHORT *cas_id, ULONG *req_id)
{
    OOB_INFO_REQ oob_info_req;
    MEMORY_TAG fecm_resp_tag;
    ULONG response_size;
    STATUS status = NOT_OK;
   
    oob_info_req.synch = FALSE;
    oob_info_req.oob_callback = OobFecmCallback;

    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;

    oob_info_req.info_req.oig_info_req.oig_api = OIG_SI_API_GET_FECM;

    oob_info_req.info_req.oig_info_req.oig_req.get_fecm_req.event_id = event_ref->event_id;    
    oob_info_req.info_req.oig_info_req.oig_req.get_fecm_req.service_ref.service_id
                         = event_ref->service_id;    
    oob_info_req.info_req.oig_info_req.oig_req.get_fecm_req.service_ref.transport_stream_id
                         = event_ref->transport_stream_id;
    oob_info_req.info_req.oig_info_req.oig_req.get_fecm_req.service_ref.original_network_id
                         = event_ref->original_network_id;
                         
    oob_info_req.info_req.oig_info_req.oig_req.get_fecm_req.cas_id = *cas_id;
    oob_info_req.info_req.oig_info_req.oig_req.get_fecm_req.fecm_enum = 0x00; /* For future use.  Shall be set to 0x00 */
    
    response_size =  sizeof(OIG_SI_GET_FECM_RES);

    if((status = CMIMemoryRequest(&fecm_resp_tag, NO_DISCARD, response_size)) == OK)
    {
        GetSIRequestIdentifier(&oob_info_req.oob_req_id);

        if((status = OOB_InfoRequest(&oob_info_req, fecm_resp_tag)) == OK)
        {
            *req_id = oob_info_req.oob_req_id;
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGFecmRequest",
                            "OOB_InfoRequest Failed!!! with status = %d", status));
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGFecmRequest",
                        "CMIMemoryRequest Failed!!! with status = %d", status));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : OOB_RequestFecm
 *  Description   : Requests FECM through out of band
 *
 *  Parameters    : [In] DVB_EVENT_REF *event_ref
 *                  [In] USHORT cas_id
 *                  [Out] ULONG *req_id
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
ULONG OOB_RequestFecm(DVB_EVENT_REF *event_ref, USHORT cas_id, ULONG *req_id)
{
    STATUS status = NOT_OK;
        
    if(status = SendOIGFecmRequest(event_ref, &cas_id, req_id) != OK)
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"OOB_RequestFecm",
                        "SendOIGFecmRequest Failed!!! with status = %d", status));
    }

    return status;
}


/*******************************************************************************
 *  Function Name : OobFecmCallback
 *  Description   : Callback function, called by oob module once it gets OIG responce
 *
 *  Parameters    : [In] OOB_STATUS status 
 *                  [In] MEMORY_TAG resp_tag
 *                  [In] OOB_REQ_ID req_id
 *
 *  Returns       : Status
 ******************************************************************************/
STATUS OobFecmCallback(OOB_STATUS status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id)
{
    CA_FECM_RESULT_OOB payload;
      
    if((status == OK) && (resp_tag != NULL))
    {
        payload.req_id = req_id;
        payload.fecm_data_tag = resp_tag;

        CaFecmAcquiredOob(&payload);
    }

    return status;
}

#endif /* ENABLE_OOB_SUPPORT */

