/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        	: PCDB
*  Task/Module Name     : pcdb_task
*  File Name           	: pcdb_task.c
*  Author              	: Jithendra Devegowda
*  Creation Date       	:
*
*  Description         	: Implements the PCDB Task and related semaphores
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xdebug_ng.h"
#include "xporting.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_client.h"
#include "pcdb_db.h"
#include "pwrap_ctlg.h"

XDEBUG_DEFINE_FILE("pcdb_task.c", PCDB);

#define PCDB_TASK_NAME              "PCDBTASK"
#define PCDB_TASK_PRIORITY          X_NDS_OS_PRIORITY_100
#define PCDB_TASK_STACK_SIZE        (4048)
#define PCDB_MESSAGE_QUEUE_SIZE     (30)
#define PCDB_TASK_MSG_SIZE          sizeof(XMSG)

extern void*    		task_sync_sem;
PCDB_SEM                update_sem;
PCDB_SEM                databse_sem;
PCDB_SEM                session_sem;
PCDB_SEM                client_sem;

PCDB_SEM_HNDL	        updateSemaphoreHandle;							
static XULONG   		pcdbTaskHandle;
static XBOOL            isPcdbTaskRunning = XFALSE;
XUCHAR					bIs_PCDB_DB_Ready = XFALSE;


PRVFUNC XSTATUS PCDB_CreateSemaphore(PCDB_SEM_HNDL semaHandle);
PRVFUNC XSTATUS PCDB_DestroySemaphore(PCDB_SEM_HNDL semaHandle);
PRVFUNC XSTATUS PCDB_Get_Async(XULONG sessionIndex);
PRVFUNC XSTATUS PCDB_Task_Search_Trigger(XULONG  sessionIndex,
                                         PCDB_UPDATE_SEQ_NO seq_no);

PUBFUNC XSTATUS PCDB_InitSemaphores(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_InitSemaphores)

    XSTATUS pcdbStat = X_OK;
    XDEBUG_LOW_REPORT_0(0u, "PCDB Create Semaphores");

    
    updateSemaphoreHandle = &update_sem;
    dbSemaphoreHandle = &databse_sem;
    hPCDBSsnSemHndl = &session_sem;
    clientSemaphoreHandle = &client_sem;

    /* create semaphore to handle catalog updates */
	pcdbStat = PCDB_CreateSemaphore(updateSemaphoreHandle);
	XERR_GO(XSTATUS_OK == pcdbStat);
    
    /* create semaphore to handle data base and the clients*/    
	pcdbStat = PCDB_CreateSemaphore(dbSemaphoreHandle);
	XERR_GO(XSTATUS_OK == pcdbStat);
    
    /* create a semaphore to handle multiple sessions */
	pcdbStat = PCDB_CreateSemaphore(hPCDBSsnSemHndl);
	XERR_GO(XSTATUS_OK == pcdbStat);

    /* create a semaphore to handle multiple Clients*/
	pcdbStat = PCDB_CreateSemaphore(clientSemaphoreHandle);
	XERR_GO(XSTATUS_OK == pcdbStat);

    XDEBUG_EXIT_POINT;
    return pcdbStat;
}

PUBFUNC XSTATUS PCDB_DestroySemaphores(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_DestroySemaphores)

    XSTATUS pcdbStat = X_OK;
    XDEBUG_LOW_REPORT_0(0u, "PCDB Destroy Semaphores");
    
    /* destroy semaphore that handles catalog updates */
	pcdbStat = PCDB_DestroySemaphore(updateSemaphoreHandle);
	XERR_GO(XSTATUS_OK == pcdbStat);
    
    /* destroy semaphore that handles data base and the clients*/    
	pcdbStat = PCDB_DestroySemaphore(dbSemaphoreHandle);
	XERR_GO(XSTATUS_OK == pcdbStat);
    
    /* destroy semaphore that handles multiple sessions */
	pcdbStat = PCDB_DestroySemaphore(hPCDBSsnSemHndl);
	XERR_GO(XSTATUS_OK == pcdbStat);

	/* destroy semaphore that handles multiple clients*/
	pcdbStat = PCDB_DestroySemaphore(clientSemaphoreHandle);
	XERR_GO(XSTATUS_OK == pcdbStat);

	XDEBUG_EXIT_POINT;
    return pcdbStat;
}

PUBFUNC XSTATUS PCDB_CreateTask(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_CreateTask)

    XSTATUS     status = XSTATUS_OK;

    if(!isPcdbTaskRunning)
    {
        pcdbTaskHandle = PCDB_ILLEGAL_TASK_HANDLE;

        /* Create the PCDB Queue and Task */
        status = X_NDS_OS_CreateProcess(PCDB_TASK_NAME,
                                        PCDB_Task,
                                        PCDB_TASK_PRIORITY,
                                        PCDB_TASK_STACK_SIZE,
                                        PCDB_MESSAGE_QUEUE_SIZE,
                                        PCDB_TASK_MSG_SIZE,
                                        &pcdbTaskHandle);
        XERR_CHECK_RAISE((status == X_NDS_OS_STATUS_OK), status, XSTATUS_ERROR);
        isPcdbTaskRunning = XTRUE;
        pcdb_state = E_PCDB_INT_ST_INITIALIZED;
        XDEBUG_LOW_REPORT_1(0u, "task status is %d", status);
    }

    XDEBUG_EXIT_POINT;
    return status;
}

void PCDB_Task(void* pdata)
{
    XDEBUG_DEFINE_FUNC(PCDB_Task) 

	XUSHORT  			messageStatus = X_NDS_OS_STATUS_OK;
	XMSG        		pcdbMessage;
	XULONG      		sessionIndex;
	XSTATUS				status = XSTATUS_ERROR;
    PCDB_UPDATE_SEQ_NO  seq_no = 0;
    XDEBUG_LOW_REPORT_0(0u, "PCDB Task entered \n");

#ifdef XTVSER_CONFIG_MW_NDS_CORE
    X_NDS_OS_RequestSemaphore(task_sync_sem);

    X_NDS_OS_ReleaseSemaphore(task_sync_sem);
#endif

    while(XTRUE)
    {
        XDEBUG_LOW_REPORT_0(0u,"WAITING FOR MESSAGE");
        /* Get a message from the queue */
        memset(&pcdbMessage, 0, sizeof(XMSG));
        while(pcdbTaskHandle == PCDB_ILLEGAL_TASK_HANDLE)
        {
            X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
        }
        messageStatus = X_NDS_OS_Get_MessageEx(
                        pcdbTaskHandle, 
                        (void*) &pcdbMessage, 
                        sizeof(XMSG));

        if((messageStatus == X_NDS_OS_STATUS_OK) && (pcdbMessage.msg_class == XTVSER_MSG_CLASS))
        {
            switch(pcdbMessage.type)
            {
				case PCDB_EVENT_POPULATE_DATABASE:
                    XDEBUG_LOW_REPORT_0(0u, "PCDB PopulateDB message received");
						/*Create(open) a DB*/
					if((pcdb_state == E_PCDB_INT_ST_INITIALIZED) || 
					   (pcdb_state == E_PCDB_INT_ST_DB_KILLED))
					{
						status = PCDB_CreateDB();
						if(status == XSTATUS_OK){
							pcdb_state = E_PCDB_INT_ST_DB_CREATED;
						}
					}
					if((pcdb_state == E_PCDB_INT_ST_DB_CREATED) || 
					   (pcdb_state == E_PCDB_INT_ST_LIVSCHEMA_FLUSHED))
					{
						status = PCDB_CreateSchema(currentPcdbMode);
						if(XSTATUS_OK == status){
							status = PCDB_CreateUpdateCtlgSchema();
						}
						if(status == XSTATUS_OK) {
							pcdb_state = E_PCDB_INT_ST_PVRSCHEMA_READY;
						}
					}
					if(status == XSTATUS_OK) {
						/*Notify registered clients about the current DB status - Populating PVR DB*/
						pcdb_state = E_PCDB_INT_ST_POPULATING_PVR_DB;
						PCDB_CLIENT_DBStatNotify(PCDB_DB_STATUS_POPULATING_PVR_DB);
						/*Populate PVR DB*/
						PCDB_PopulatePvrDatabase();
#ifdef  XTVSER_FEATURE_XTAG
                        /*Populate Tag Table*/
                        PCDB_PopulateTagTable();
#endif
						/*Notify registered clients about the current DB status - Populated PVR DB*/
						pcdb_state = E_PCDB_INT_ST_POPULATED_PVR_DB;
						PCDB_CLIENT_DBStatNotify(PCDB_DB_STATUS_POPULATED_PVR_DB);
						
						/*Register for XClient notifications after populate*/
						status = PCDB_XClientNotifyRegister(&PCDB_ClientId);
						if(status == X_OK)
						{
							status = PCDB_WRAP_CATALOG_SetClient(PCDB_CatalogHandle, PCDB_ClientId);
						}
					}		
                    break;

                case PCDB_EVENT_FLUSH_SCHEMA:
					XDEBUG_LOW_REPORT_0(0u, "PCDB Flush Schema message received");
                    if (pcdbMessage.info.l[0] == PCDB_SCHEMA_TYPE_PVR)     {
                        status = PCDB_FlushPVRSchema();
                    }
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
					else if(pcdbMessage.info.l[0] == PCDB_SCHEMA_TYPE_LIVE)     {
						status = PCDB_FlushLiveSchema();
					}                    					
#endif
					break;

                case PCDB_EVENT_TIMER_FIRED:
                	XDEBUG_LOW_REPORT_0(0u, "PCDB Timer message received");
                    if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)     {
                        seq_no = pcdbMessage.info.l[0];
                        /* check if the sequence no posted is same as current sequence no */
                        if(seq_no == sequence_number)   {
                            PCDB_HandleXCatEvent();
                        }
                    }
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
                    else if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)   {
						PCDB_HandlePCatEvent();
					}
#endif
                    break;

                case PCDB_EVENT_START_SEARCH_SESSION:
                    XDEBUG_LOW_REPORT_0(0u, "PCDB new search message received");
                    sessionIndex = pcdbMessage.info.l[0];					
					if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
					{
                    seq_no = pcdbMessage.info.l[1];
                    PCDB_Task_Search_Trigger(sessionIndex,seq_no);
					}
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
					else if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
					{
						PCDB_Search_Start(sessionIndex);
					}
#endif
                    break;

                case PCDB_EVENT_CONTINUE_SEARCH_SESSION:
                    XDEBUG_LOW_REPORT_0(0u, "PCDB search continue message received");
                    sessionIndex = pcdbMessage.info.l[0];
                    PCDB_Search_Continue(sessionIndex);
                    break;

                case PCDB_EVENT_STOP_SEARCH_SESSION:
                    XDEBUG_LOW_REPORT_0(0u, "PCDB search stop message received");
                    sessionIndex = pcdbMessage.info.l[0];
                    PCDB_Search_Stop(sessionIndex);
                    XDEBUG_LOW_REPORT_0(0u, "after STOP message received");
                    break;

                case PCDB_EVENT_GET_RESULTS_ASYNC:
                    XDEBUG_LOW_REPORT_0(0u, "PCDB Get Aync Results message received");
                    sessionIndex = pcdbMessage.info.l[0];
                    PCDB_Get_Async(sessionIndex);
                    XDEBUG_LOW_REPORT_0(0u, "after Results Async message received");
                    break;

                default:
                    break;
            }
        }
    }
}

PUBFUNC XSTATUS PCDB_LockSem(PCDB_SEM_HNDL sem_handle)
{
    XDEBUG_DEFINE_FUNC(PCDB_Lock) 
	int status;
	XSTATUS  pcdbStat = X_OK;
	XLONG    t_id = PCDB_ILLEGAL_TASK_HANDLE;
    
	t_id = X_NDS_OS_Get_Task_Handle();

    if ( sem_handle->numLocks < 0 )
    {
        pcdbStat = X_ERROR;
        XDEBUG_ASSERT(sem_handle->numLocks > 0 );       
    }
    
    if (pcdbStat == X_OK) 
    {
        if ((sem_handle->thread_id != t_id) || (sem_handle->numLocks == 0 ))
        {
            status  = X_NDS_OS_RequestSemaphore(sem_handle->sem );
            XERR_CHECK_RAISE((status == X_NDS_OS_STATUS_OK), 
                                            pcdbStat, XSTATUS_ERROR);
            sem_handle->thread_id = X_NDS_OS_Get_Task_Handle();
        } 
        sem_handle->numLocks++;
    }   

    XDEBUG_ASSERT(pcdbStat == X_OK);    
    
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}

PUBFUNC XSTATUS PCDB_UnlockSem(PCDB_SEM_HNDL sem_handle)
{
    XDEBUG_DEFINE_FUNC(PCDB_Unlock) 
	int      status;
	XSTATUS  pcdbStat = X_OK;
	XLONG    t_id = PCDB_ILLEGAL_TASK_HANDLE;
    
	t_id = X_NDS_OS_Get_Task_Handle();
    
    if (( sem_handle->thread_id != t_id)|| ( sem_handle->numLocks < 0 ))
    { 
        pcdbStat = X_ERROR;
        XDEBUG_ASSERT(sem_handle->thread_id == X_NDS_OS_Get_Task_Handle() );    
        XDEBUG_ASSERT(sem_handle->numLocks > 0);
    }
    
    if (pcdbStat == X_OK)
    {       
        if (sem_handle->thread_id == t_id)
        {
            sem_handle->numLocks--;
            if (sem_handle->numLocks == 0)
            {
                sem_handle->thread_id = PCDB_ILLEGAL_TASK_HANDLE;
                status = X_NDS_OS_ReleaseSemaphore(sem_handle->sem);
                XERR_CHECK_RAISE((status == X_NDS_OS_STATUS_OK),
                                        pcdbStat, XSTATUS_ERROR);
            }
        }   
    }   

    XDEBUG_EXIT_POINT;
    return pcdbStat;
}

PUBFUNC XSTATUS PCDB_SendMessage(XMSG*   msg)
{
    XDEBUG_DEFINE_FUNC(PCDB_SendMessage) 

	XSTATUS    messageStatus = X_NDS_OS_STATUS_FAIL;
	messageStatus = X_NDS_OS_Send_MessageEx(pcdbTaskHandle, msg, sizeof(XMSG));
	return messageStatus;
}

/* -------- Private Functions------*/
    
PRVFUNC XSTATUS PCDB_CreateSemaphore(PCDB_SEM_HNDL sem_handle)
{
    XDEBUG_DEFINE_FUNC(PCDB_CreateSemaphore)

    XSTATUS         status = XSTATUS_ERROR;

    status = X_NDS_OS_CreateSemaphore(&(sem_handle->sem),1);
    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
    status = XSTATUS_OK;

    XDEBUG_EXIT_POINT;
    return status;
}


PRVFUNC XSTATUS PCDB_DestroySemaphore(PCDB_SEM_HNDL sem_handle)
{
    XDEBUG_DEFINE_FUNC(PCDB_DestroySemaphore)

    XSTATUS         status = XSTATUS_ERROR;

    status = X_NDS_OS_DestroySemaphore(sem_handle->sem);
    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
    status = XSTATUS_OK;

    XDEBUG_EXIT_POINT;
    return status;
}

PRVFUNC XSTATUS PCDB_Get_Async(XULONG sessionIndex)
{
    XDEBUG_DEFINE_FUNC(PCDB_Get_Async)
        
    XSTATUS					    pcdbStat = X_OK;
    PCDB_SEARCH_SESSION* 	    pSearchSsn = NULL;

    XDEBUG_APIENTER_0(0u, "ENTRY");

    pSearchSsn = &gPcdbSearchSessions[sessionIndex];
    PCDB_Lock(pSearchSsn->hSsnSemHndl);
    XDEBUG_LOW_REPORT_0(0u,"PCDB_Get_Async Locked");	

    if(pSearchSsn->pcdbRetrieveAsyncData != PCDB_INVALID_CLIENT_USER_DATA)
    {
        PCDB_CLIENT_RetrieveAsyncNotify(pSearchSsn->hSessionHandle,
        pSearchSsn->pcdbRetrieveAsyncData);
    }

    pSearchSsn->pcdbRetrieveAsyncData = PCDB_INVALID_CLIENT_USER_DATA;
    
    pcdbStat = X_OK;
    PCDB_Unlock(pSearchSsn->hSsnSemHndl);
    XDEBUG_LOW_REPORT_0(0u,"PCDB_Get_Async Unlocked");	
    
    XDEBUG_APIEXIT_1(0u, "Status = %u", pcdbStat);
    return pcdbStat;

}

/*This API is specific to PVR mode only for Aggregated Planner. CQ 1732683*/
PRVFUNC XSTATUS PCDB_Task_Search_Trigger(XULONG  sessionIndex,
                                         PCDB_UPDATE_SEQ_NO seq_no)
{
    XDEBUG_DEFINE_FUNC(PCDB_Task_Search_Trigger)

    XULONG      update_count = 0;
	XSTATUS		pcdbStat = X_OK;
   	XMSG		msg;

    XDEBUG_APIENTER_2(0u,"seq_no %d, Session :%lu",seq_no,sessionIndex);
    
    pcdbStat = PCDB_Update_GetUpdatetableCount(sequence_number,&update_count);
    if((update_count > 0) && PCDB_IS_IN_MIN_UPDATE_DELAY &&
        ((seq_no == sequence_number) || (seq_no == 0)))  {
        XDEBUG_LOW_REPORT_2(0u,"%lu updates pending(Seq NO :%d)!! reposting",
            update_count, sequence_number);
        /*repost untill time out*/
        msg.type = PCDB_EVENT_START_SEARCH_SESSION;
        msg.msg_class = XTVSER_MSG_CLASS;
        msg.info.l[0] = sessionIndex;
        msg.info.l[1] = sequence_number;
        XERR_CHECK_RAISE((PCDB_SendMessage(&msg) == X_OK), pcdbStat, XSTATUS_PARAM_ERROR);
    }
    else {
        if((update_count > 0 ) &&
           ((seq_no == sequence_number) || (seq_no == 0))){
            pcdbStat = ALARM_ClearREL(&PCDBTimer);
            if(pcdbStat == XSTATUS_OK)      {
                XDEBUG_LOW_REPORT_0(0u,"The timer CLEARED!!");                        
                timerSet = XFALSE;
                XDEBUG_LOW_REPORT_0(0u,"force_update database");
                /*force update the database*/
					PCDB_HandleXCatEvent();
            }
        }
        PCDB_Search_Start(sessionIndex);
    }
    XDEBUG_EXIT_POINT;
    return pcdbStat;
}
