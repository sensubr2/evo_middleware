/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       			 : PVR Compact Database
*  Task/Module Name   		 	 : PCDBCLIENT
*  File Name           			 :pcdb_client.c
*  Author           	   			 : Jithendra Devegowda
*  Creation Date       			 :18\10\2011
*
*  Description         			 :
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


/* project include files */
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"
#include "pcdb_db.h"
#include "xinfo.h"
#include "ctlg.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("pcdb_client.c", PCDB);

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
PCDB_SEARCH_SESSION*        gPcdbSearchSessions;
PCDB_CLIENT_CONTEXT_PARAM*  gPcdbClientContextInfo;

PCDB_SEM_HNDL 			    hPCDBSsnSemHndl;
PCDB_SEM_HNDL               clientSemaphoreHandle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS PCDB_CLIENT_Prv_SaveShortInfo(_in_ PCDB_SESSION_HANDLE sessionHandle,
                                                   _in_out_ PCDB_SEARCH_RESULT*  searchResult,
                                                   _in_ XULONG prog_id_index);
PRVFUNC XSTATUS	PCDB_CLIENT_Prv_AllocateFreeSlotForClient(_out_ PCDB_CLIENT_HANDLE *pClient_handle);
PRVFUNC XSTATUS PCDB_CLIENT_Prv_FreeSearchSsn(_in_ PCDB_SEARCH_SESSION* pSearchSsn);
PRVFUNC XSTATUS PCDB_CLIENT_Prv_FreeClientContextParams(PCDB_CLIENT_HANDLE client_handle);
PRVFUNC XSTATUS PCDB_CLIENT_Prv_FetchIntegerField(XULONG* ptrInt,
					PCDB_CTLG_TABLE_FIELDS catField,XULONG* prprdStmnt);

PRVFUNC XSTATUS PCDB_CLIENT_Prv_FetchShortField(XUSHORT* ptrInt,
					PCDB_CTLG_TABLE_FIELDS catField,XULONG* prprdStmnt);

PRVFUNC XSTATUS PCDB_CLIENT_Prv_FetchBlobField(XUCHAR* ptrBlob,
					PCDB_CTLG_TABLE_FIELDS catField,XULONG* prprdStmnt);

PRVFUNC XSTATUS PCDB_CLIENT_Prv_FetchStringField(XUCHAR *ptrStr,
				PCDB_CTLG_TABLE_FIELDS catField,XULONG* prprdStmnt);
PRVFUNC XSTATUS PCDB_CLIENT_Prv_IncrementSessionCounter(PCDB_CLIENT_HANDLE client_handle, PCDB_SESSION_TYPE session_type);
PRVFUNC XSTATUS PCDB_CLIENT_Prv_DecrementSessionCounter(PCDB_CLIENT_HANDLE client_handle, PCDB_SESSION_TYPE session_type);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/


PUBFUNC XSTATUS PCDB_CLIENT_AddClient(PCDB_CLIENT *pClient ,PCDB_CLIENT_HANDLE *pClient_handle)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_AddClient)

    XSTATUS 						status = XSTATUS_ERROR;
    XSTATUS 						lockStatus = XSTATUS_ERROR;	
    PCDB_CLIENT_CONTEXT_PARAM		*pclientContextInfo = NULL;

    //XDEBUG_APIENTER_0(0u, "ENTRY");

    lockStatus = PCDB_Lock(clientSemaphoreHandle);

    status = PCDB_CLIENT_Prv_AllocateFreeSlotForClient(pClient_handle);
    XERR_GO(status == XSTATUS_OK);

    status = PCDB_CLIENT_GetClientContextParam(&pclientContextInfo,*pClient_handle);
    XERR_GO(status == XSTATUS_OK);

    memcpy(&(pclientContextInfo->pcdbClientInfo), pClient, sizeof(PCDB_CLIENT));
    status = XSTATUS_OK;

    //XDEBUG_APIEXIT_1(0u, "EXIT: client Handle = 0x%08lx", *pClient_handle);

    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(clientSemaphoreHandle);
    }
    return	status;	
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_RemoveClient(PCDB_CLIENT_HANDLE client_handle)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_AddClient)

    XSTATUS 						status = XSTATUS_ERROR;
    XSTATUS 						lockStatus = XSTATUS_ERROR;	

    //XDEBUG_APIENTER_0(0u, "ENTRY");

    lockStatus = PCDB_Lock(clientSemaphoreHandle);

    status = PCDB_CLIENT_Prv_FreeClientContextParams(client_handle);
    XERR_GO(X_OK == status);
    status = XSTATUS_OK;
    //XDEBUG_APIEXIT_0(0u, "EXIT");

    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(clientSemaphoreHandle);
    }
    return	status;	
}

PUBFUNC XUCHAR PCDB_CLIENT_IsFreeSsnForClient(PCDB_CLIENT_HANDLE client_handle, PCDB_SESSION_TYPE session_type)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_IsFreeSsnForClient)

    XSTATUS 						status = XSTATUS_ERROR;
    XSTATUS 						lockStatus = XSTATUS_ERROR; 
    PCDB_CLIENT_CONTEXT_PARAM		*pclientContextInfo = NULL;
    XUCHAR							isFreeSsn = XFALSE;	

    //XDEBUG_APIENTER_0(0u, "ENTRY");
    lockStatus = PCDB_Lock(clientSemaphoreHandle);

    status = PCDB_CLIENT_GetClientContextParam(&pclientContextInfo,client_handle);

    XERR_GO(status == XSTATUS_OK);

	switch(session_type)
    {
		case PCDB_SESSION_TYPE_SEARCH:
			XERR_CHECK_RAISE((pclientContextInfo->sessionCount < pclientContextInfo->pcdbClientInfo.max_sessions),status, X_ERROR);
    	isFreeSsn = XTRUE;
			break;

		case PCDB_SESSION_TYPE_UPDATE:
			XERR_CHECK_RAISE((pclientContextInfo->updateSessionCount < pclientContextInfo->pcdbClientInfo.max_update_sessions),status, X_ERROR);
			isFreeSsn = XTRUE;
			break;

		case PCDB_SESSION_TYPE_RETRIEVE:
			XERR_CHECK_RAISE((pclientContextInfo->retrieveSessionCount < pclientContextInfo->pcdbClientInfo.max_retrieve_sessions),status, X_ERROR);
			isFreeSsn = XTRUE;
			break;

		default:
			break;
    }
	
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(clientSemaphoreHandle);
    }
    return isFreeSsn;
}
/*===========================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_DBStatNotify(PCDB_DB_STATUS dbStatus)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_DBStatNotify)

    XSTATUS                                                 pcdbStat = X_OK;
    XSTATUS                                                 lockStatus = XSTATUS_ERROR;
    XULONG                                                   clientHandle = PCDB_FIRST_CLIENT_INDEX;
    PCDB_CLIENT_CONTEXT_PARAM*             pPcdbClient;

    switch(dbStatus)    {
        case PCDB_DB_STATUS_POPULATED_LIVE_DB:
        case PCDB_DB_STATUS_POPULATED_PVR_DB: 
            bIs_PCDB_DB_Ready = XTRUE;            
            break;
        default:
            bIs_PCDB_DB_Ready= XFALSE;            
            break;
    }

    //XDEBUG_APIENTER_0(0u, "ENTRY");
    lockStatus = PCDB_Lock(clientSemaphoreHandle);

    for(clientHandle = PCDB_FIRST_CLIENT_INDEX; clientHandle <= PCDB_MaxSupportedClients; clientHandle++)
    {
        pcdbStat = PCDB_CLIENT_GetClientContextParam(&pPcdbClient, clientHandle);
        /* call the call back fucntion */
        if(NULL != pPcdbClient->pcdbClientInfo.pCb_notify_db_status)
        {
            pPcdbClient->pcdbClientInfo.pCb_notify_db_status(dbStatus);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"CallBack Failed");
        }
    }
    //XDEBUG_APIEXIT_0(0u, "EXIT");

    //XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(clientSemaphoreHandle);
    }
    return pcdbStat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_CLIENT_SearchStatNotify(PCDB_SESSION_HANDLE sessionHandle,
                                             PCDB_SEARCH_STATUS searchStatus,
                                             XULONG num_results,
                                             PCDB_CLIENT_USER_DATA userData)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_SearchStatNotify)
        
        
    XSTATUS                     pcdbStat = XSTATUS_OK;
	XSTATUS 					lockStatus = XSTATUS_ERROR;	
    PCDB_CLIENT_HANDLE          clientHandle = PCDB_GET_CLIENT_HANDLE(sessionHandle);
    PCDB_CLIENT_CONTEXT_PARAM*  pPcdbClient;

    //XDEBUG_APIENTER_0(0u, "ENTRY");
	lockStatus = PCDB_Lock(clientSemaphoreHandle);
    /* is valid client handle */
    pcdbStat = PCDB_CLIENT_GetClientContextParam(&pPcdbClient, clientHandle);
    XERR_GO(XSTATUS_OK == pcdbStat);       
        
    /* call the call back fucntion */
    if((PCDB_INVALID_CLIENT_USER_DATA != userData) && 
        (NULL != pPcdbClient->pcdbClientInfo.pCb_notify_search_stat))
    {
        pPcdbClient->pcdbClientInfo.pCb_notify_search_stat(sessionHandle,
                          searchStatus, num_results, userData);
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"CallBack Failed");
    }
    //XDEBUG_APIEXIT_0(0u, "EXIT");

    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(clientSemaphoreHandle);
    }
    return pcdbStat;
}

/*=============================================================================*/
PUBFUNC XSTATUS PCDB_CLIENT_RetrieveAsyncNotify(PCDB_SESSION_HANDLE sessionHandle,
                                             PCDB_CLIENT_USER_DATA userData)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_RetrieveAsyncNotify)

    XSTATUS                     pcdbStat = X_OK;
    XSTATUS                     lockStatus = XSTATUS_ERROR;   	
    PCDB_CLIENT_HANDLE          clientHandle = PCDB_GET_CLIENT_HANDLE(sessionHandle);
    PCDB_CLIENT_CONTEXT_PARAM*  pPcdbClient;	
    XDEBUG_APIENTER_0(0u, "ENTRY");
	lockStatus = PCDB_Lock(clientSemaphoreHandle);
    /* is valid client handle */
    pcdbStat = PCDB_CLIENT_GetClientContextParam(&pPcdbClient, clientHandle);
    XERR_GO(X_OK == pcdbStat);       
        
    /* call the call back fucntion */
    if((PCDB_INVALID_CLIENT_USER_DATA != userData) && 
        (NULL != pPcdbClient->pcdbClientInfo.pCb_notify_async_retrieve))
    {
        pPcdbClient->pcdbClientInfo.pCb_notify_async_retrieve(sessionHandle,
                          userData);
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"CallBack Failed");
    }
    XDEBUG_APIEXIT_0(0u, "EXIT");

    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(clientSemaphoreHandle);
    }
    return pcdbStat;




}




/*===========================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_SearchStopNotify(PCDB_SESSION_HANDLE sessionHandle,
                                             PCDB_SEARCH_STATUS searchStatus,
                                             PCDB_CLIENT_USER_DATA userData)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_SearchStopNotify)
        
    XSTATUS                     pcdbStat = X_OK;
	XSTATUS 					lockStatus = XSTATUS_ERROR;	
    PCDB_CLIENT_HANDLE          clientHandle = PCDB_GET_CLIENT_HANDLE(sessionHandle);
    PCDB_CLIENT_CONTEXT_PARAM*  pPcdbClient;

    //XDEBUG_APIENTER_0(0u, "ENTRY");
	lockStatus = PCDB_Lock(clientSemaphoreHandle);
    /* is valid client handle */
    pcdbStat = PCDB_CLIENT_GetClientContextParam(&pPcdbClient, clientHandle);
    XERR_GO(X_OK == pcdbStat);       
        
    if((PCDB_INVALID_CLIENT_USER_DATA != userData) && 
        (NULL != pPcdbClient->pcdbClientInfo.pCb_notify_search_stop))
    {
        pPcdbClient->pcdbClientInfo.pCb_notify_search_stop(sessionHandle,
                                                           searchStatus, 
                                                           userData);
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"CallBack Failed");
    }
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(clientSemaphoreHandle);
    }
    return pcdbStat;
}

/*===========================================================================*/


PUBFUNC XSTATUS PCDB_CLIENT_SearchUpdateNotify(PCDB_SESSION_HANDLE sessionHandle,
                                             PCDB_NOTIFY_EVENT event,
                                             PCDB_CLIENT_USER_DATA userData)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_SearchUpdateNotify)
        
    XSTATUS                     pcdbStat = X_OK;
	XSTATUS 				    lockStatus = XSTATUS_ERROR;	
    PCDB_CLIENT_HANDLE          clientHandle = PCDB_GET_CLIENT_HANDLE(sessionHandle);
    PCDB_CLIENT_CONTEXT_PARAM*  pPcdbClient;

    //XDEBUG_APIENTER_0(0u, "ENTRY");
	lockStatus = PCDB_Lock(clientSemaphoreHandle);
    /* is valid client handle */
    pcdbStat = PCDB_CLIENT_GetClientContextParam(&pPcdbClient, clientHandle);
    XERR_GO(X_OK == pcdbStat);       
        
    /*  lock */    
    /* call the call back fucntion */
    if(NULL != pPcdbClient->pcdbClientInfo.pCb_notify_update)
    {
        pPcdbClient->pcdbClientInfo.pCb_notify_update(
                                sessionHandle, event, userData);
    }
    else {
        XDEBUG_LOW_REPORT_0(0u,"call back function is NULL");
    }
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    /*unlock*/
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(clientSemaphoreHandle);
    }
    return pcdbStat;
}
/*=============================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_SearchBatchUpdateNotify(PCDB_SESSION_HANDLE sessionHandle,
                                             _in_ PCDB_UPDATE_SEQ_NO update_seq_no)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_SearchUpdateNotify)
        
    XSTATUS                     pcdbStat = X_OK;
	XSTATUS 				    lockStatus = XSTATUS_ERROR;	
    PCDB_CLIENT_HANDLE          clientHandle = PCDB_GET_CLIENT_HANDLE(sessionHandle);
    PCDB_CLIENT_CONTEXT_PARAM*  pPcdbClient;

    //XDEBUG_APIENTER_0(0u, "ENTRY");
	lockStatus = PCDB_Lock(clientSemaphoreHandle);
    /* is valid client handle */
    pcdbStat = PCDB_CLIENT_GetClientContextParam(&pPcdbClient, clientHandle);
    XERR_GO(X_OK == pcdbStat);       
        
    /*  lock */    
    /* call the call back fucntion */
    if(NULL != pPcdbClient->pcdbClientInfo.pCb_notify_batch_update)
    {
        pPcdbClient->pcdbClientInfo.pCb_notify_batch_update(
                                sessionHandle, update_seq_no);
    }
    else {
        XDEBUG_LOW_REPORT_0(0u,"call back function is NULL");
    }
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    /*unlock*/
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(clientSemaphoreHandle);
    }
    return pcdbStat;
}

/*===========================================================================*/

PUBFUNC XSTATUS	PCDB_CLIENT_GetClientContextParam(PCDB_CLIENT_CONTEXT_PARAM** pclientCntxtParm,
											PCDB_CLIENT_HANDLE clientHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_GetClientContextParam)

    XSTATUS status = XSTATUS_ERROR;

    //XDEBUG_APIENTER_1(0u, "client handle = 0x%x",clientHandle);
    XERR_CHECK_RAISE((PCDB_EVAL_CLIENT_HANDLE(clientHandle)), status, XSTATUS_ERROR);

    *pclientCntxtParm = &gPcdbClientContextInfo[clientHandle - 1];
    status = XSTATUS_OK;
    //XDEBUG_APIEXIT_0(0u, "EXIT");

    XDEBUG_EXIT_POINT;
    return	status;	
}
PUBFUNC XSTATUS PCDB_CLIENT_AllocClientsAndSessions(void)
{
    
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_AllocClientsAndSessions)
    XSTATUS status = XSTATUS_OK;

    XDEBUG_LOW_REPORT_1(0U,"PCDB_MaxSupportedClients = %d\n", PCDB_MaxSupportedClients);
    XDEBUG_LOW_REPORT_1(0U,"PCDB_MaxSearchSessions = %d\n", PCDB_MaxSearchSessions);
    
    gPcdbClientContextInfo = PCDB_Malloc(PCDB_MaxSupportedClients*sizeof(PCDB_CLIENT_CONTEXT_PARAM));
    XERR_CHECK_RAISE((NULL != gPcdbClientContextInfo),status, XSTATUS_PCDB_OUT_OF_MEMORY);

    gPcdbSearchSessions = PCDB_Malloc(PCDB_MaxSearchSessions*sizeof(PCDB_SEARCH_SESSION));
    XERR_CHECK_RAISE((NULL != gPcdbSearchSessions),status, XSTATUS_PCDB_OUT_OF_MEMORY);

    XDEBUG_EXIT_POINT;
    return  status; 

}
/*===========================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_InitClients( void )
{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_InitClients)

	XSTATUS					status = XSTATUS_ERROR;
	XSTATUS                 lockStatus = XSTATUS_ERROR; 
    PCDB_CLIENT_HANDLE		client_handle = PCDB_FIRST_CLIENT_INDEX;

    //XDEBUG_APIENTER_0(0u, "ENTRY");
	lockStatus = PCDB_Lock(clientSemaphoreHandle);
	while(client_handle <= PCDB_MaxSupportedClients)
	{
		status = PCDB_CLIENT_Prv_FreeClientContextParams(client_handle);
		XERR_CHECK_RAISE((status == XSTATUS_OK),status,XSTATUS_ERROR);
		client_handle++;
	}
	status = XSTATUS_OK;
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(clientSemaphoreHandle);
    }
    return status;	
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_TermClients(void )
{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_TermClients)

	XSTATUS	    status = XSTATUS_ERROR;
    XUSHORT	    clientHandle = 0;
	XSTATUS     lockStatus = XSTATUS_ERROR; 

    //XDEBUG_APIENTER_0(0u, "ENTRY");
	lockStatus = PCDB_Lock(clientSemaphoreHandle);

	for(clientHandle = PCDB_FIRST_CLIENT_INDEX;clientHandle <= PCDB_MaxSupportedClients;clientHandle++)
	{
		status = PCDB_CLIENT_Prv_FreeClientContextParams(clientHandle);	
		XERR_GO(status == XSTATUS_OK);
	}
	status = XSTATUS_OK;
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(clientSemaphoreHandle);
    }
    return status;	
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_CLIENT_FreeSearchSsnParams(PCDB_SESSION_HANDLE session_handle,
                                          XBOOL isSessionFreed)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_FreeSearchSsnParams)

    XSTATUS      			status = XSTATUS_OK;
    XSTATUS      			lockStat = X_ERROR;
    PCDB_SEARCH_SESSION*   	pSearchSsn = NULL;
		
    //XDEBUG_APIENTER_1(0u, "ENTRY: session_handle = 0x%08lx",session_handle);
	/*need to revisit*/
    XERR_CHECK_RAISE((XSTATUS_OK == PCDB_CLIENT_GetSearchSession(session_handle, &pSearchSsn)),
                      status,
                      X_ERROR);
    
	lockStat = PCDB_Lock(pSearchSsn->hSsnSemHndl);
	XERR_CHECK_RAISE((lockStat == XSTATUS_OK), status, X_ERROR);

	XERR_CHECK_RAISE(((session_handle != PCDB_INVALID_SESSION_HANDLE) && 
	                  (session_handle == pSearchSsn->hSessionHandle)), 
										status, XSTATUS_INVALID_HANDLE);
    if(PCDB_INVALID_CLIENT_USER_DATA != pSearchSsn->pcdbStartClientData)
    {
        PCDB_CLIENT_SearchStatNotify(session_handle,
                                 PCDB_SEARCH_STATUS_CLOSED,
                                 0,
                                 pSearchSsn->pcdbStartClientData);
        pSearchSsn->pcdbStartClientData = PCDB_INVALID_CLIENT_USER_DATA;
    }
    if(PCDB_INVALID_CLIENT_USER_DATA != pSearchSsn->pcdbStopClientData)
    {
        PCDB_CLIENT_SearchStopNotify(session_handle,
                                 PCDB_SEARCH_STATUS_CLOSED,
                                 pSearchSsn->pcdbStopClientData);
        pSearchSsn->pcdbStopClientData = PCDB_INVALID_CLIENT_USER_DATA;
    }
    PCDB_CLIENT_Prv_FreeSearchSsn(pSearchSsn);

    if(XTRUE == isSessionFreed)
    {
		status = PCDB_CLIENT_Prv_DecrementSessionCounter(PCDB_GET_CLIENT_HANDLE(session_handle), pSearchSsn->sessionData.session_type);
   	    XERR_GO(status == XSTATUS_OK);
        pSearchSsn->hSessionHandle = PCDB_INVALID_SESSION_HANDLE;
    }
    else
    {       
        pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_CLOSED;
    }
    //XDEBUG_APIEXIT_0(0u, "EXIT");
	
    XDEBUG_EXIT_POINT;
    if(lockStat == XSTATUS_OK)
    {
     	PCDB_Unlock(pSearchSsn->hSsnSemHndl);
    }
    return status;    
}


PUBFUNC XSTATUS PCDB_CLIENT_AllocSsn(_in_ PCDB_CLIENT_HANDLE client_handle, 
                                           _in_  PCDB_SESSION_DATA  session_data,
                                           _out_ PCDB_SESSION_HANDLE *pSession_handle )
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_AllocSsn)

    XULONG  				sessionSlot = 0;
    XSTATUS      			status = X_ERROR;
    XSTATUS      			lockStat = X_ERROR;
    PCDB_SEARCH_SESSION*    pSearchSsn = NULL;
    XDEBUG_APIENTER_1(0u, "%s session",
        ((session_data.session_type == PCDB_SESSION_TYPE_UPDATE)?
        "update":"search"));

    //printf("sessionSlot = %d, PCDB_MaxSearchSessions = %d\n", sessionSlot, PCDB_MaxSearchSessions);

    while(PCDB_MaxSearchSessions > sessionSlot)
    {
		pSearchSsn = &(gPcdbSearchSessions[sessionSlot]);
        lockStat = PCDB_Lock(pSearchSsn->hSsnSemHndl);
        XDEBUG_LOW_REPORT_1(0U," pSearchSsn->eUsageStatus = %d\n", pSearchSsn->eUsageStatus);
        if(pSearchSsn->eUsageStatus == PCDB_SESSION_STATUS_FREE)
        {
            *pSession_handle = PCDB_CREATE_SSN_HNDL(client_handle,sessionSlot,pSearchSsn);
			XDEBUG_LOW_REPORT_2(0u, "PCDB client : Session Handle: 0x%08lx (%lu)",
									*pSession_handle, *pSession_handle);
			if(PCDB_MAX_SEARCH_HANDLE == pSearchSsn->ui16SrchSsnHandle)
            {
                pSearchSsn->ui16SrchSsnHandle = PCDB_INITIAL_SEARCH_HANDLE;
            }
            else
            {
                pSearchSsn->ui16SrchSsnHandle++;
            }
            /*Set the session status to created*/
            pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_CREATED;
			pSearchSsn->hSessionHandle = *pSession_handle;
            
            pSearchSsn->pcdbResultLang = *SYSTEMLANG_ISO639_NONE;
            pSearchSsn->pcdbResultEncoding = SYSTEMSTRING_ENCODING_UTF8;
            pSearchSsn->sessionData.session_type= session_data.session_type;
            
            status = XSTATUS_OK;
			if(lockStat == XSTATUS_OK)
			{
				/* unlock if a free session is allocated*/
				PCDB_Unlock(pSearchSsn->hSsnSemHndl);
			}
            break;
        }
		if(lockStat == XSTATUS_OK)
        {
            PCDB_Unlock(pSearchSsn->hSsnSemHndl);
        }
        sessionSlot++;
    }
    if(XSTATUS_OK == status)
	{
		status = PCDB_CLIENT_Prv_IncrementSessionCounter(client_handle, session_data.session_type);
        if(status == XSTATUS_OK)
        {
            XDEBUG_LOW_REPORT_0(0u, "PCDB Client : Allocate Session Success");
        }
        else
        {
        	status = PCDB_CLIENT_FreeSearchSsnParams(*pSession_handle, XTRUE);
        }
	}
	else 
	{
		XDEBUG_LOW_REPORT_0(0u, "PCDB client : Allocate Session Failed");
	}

    //XDEBUG_APIEXIT_0(0u, "EXIT");
//    XDEBUG_EXIT_POINT;
    return status;
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_InitSearchSessions(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_InitSearchSessions)

    XSTATUS                status = XSTATUS_ERROR;
	XSTATUS	               lockStatus = XSTATUS_ERROR;
    PCDB_SESSION_INDEX     sessionSlot = 0;
    PCDB_SEARCH_SESSION*   pSearchSsn;
    //XDEBUG_APIENTER_0(0u, "ENTRY");

	lockStatus = PCDB_Lock(hPCDBSsnSemHndl);
	XERR_GO(lockStatus == XSTATUS_OK);

    pSearchSsn = &(gPcdbSearchSessions[0]);
    /*Loop till all Search sessions are initialized*/
    while(sessionSlot < PCDB_MaxSearchSessions)
    {
		pSearchSsn->hSessionHandle = PCDB_INVALID_SESSION_HANDLE;		
        status = PCDB_CLIENT_Prv_FreeSearchSsn(pSearchSsn);
        XERR_GO(status == XSTATUS_OK);
        pSearchSsn->hSsnSemHndl = hPCDBSsnSemHndl;
		pSearchSsn->ui16SrchSsnHandle = PCDB_INITIAL_SEARCH_HANDLE;
        status = XSTATUS_OK;
        pSearchSsn++;
		sessionSlot++;
    }
    //XDEBUG_APIEXIT_0(0u, "EXIT");
   
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(hPCDBSsnSemHndl);
    }
	return status;
}

PUBFUNC XSTATUS PCDB_CLIENT_TermSessions(void)
{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_TermSessions)

    XSTATUS                status = XSTATUS_ERROR;
	XSTATUS	               lockStatus = XSTATUS_ERROR;
    PCDB_SESSION_INDEX     sessionSlot = 0;
    PCDB_SEARCH_SESSION*   pSearchSsn;

    //XDEBUG_APIENTER_0(0u, "ENTRY");
	lockStatus = PCDB_Lock(hPCDBSsnSemHndl);
	XERR_GO(lockStatus == XSTATUS_OK);

    pSearchSsn = &(gPcdbSearchSessions[0]);
    /*Loop till all Search sessions are initialized*/
    while(sessionSlot < PCDB_MaxSearchSessions)
    {
        status = PCDB_CLIENT_Prv_FreeSearchSsn(pSearchSsn);
        XERR_GO(status == XSTATUS_OK);
        status = XSTATUS_OK;
        pSearchSsn++;
		sessionSlot++;
    }
    //XDEBUG_APIEXIT_0(0u, "EXIT");
   
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(hPCDBSsnSemHndl);
    }
    return status;
}

PUBFUNC XSTATUS PCDB_CLIENT_Term_Active_Sessions(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Term_Active_Sessions)

    XSTATUS                status = XSTATUS_ERROR;
    XSTATUS                ssnlockStatus = XSTATUS_ERROR;
    XSTATUS                clilockStatus = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*   pSearchSsn;
    XULONG                 itr_sessions = 0;
    PCDB_CLIENT_HANDLE     client_handle;
    PCDB_CLIENT_CONTEXT_PARAM       *pclientContextInfo = NULL;
    //XDEBUG_APIENTER_0(0u, "ENTRY");

	pSearchSsn = &(gPcdbSearchSessions[0]);
    
    ssnlockStatus  = PCDB_Lock(hPCDBSsnSemHndl);
    XERR_GO(ssnlockStatus  == XSTATUS_OK);
    clilockStatus = PCDB_Lock(clientSemaphoreHandle);
    XERR_GO(clilockStatus  == XSTATUS_OK);
    itr_sessions = 0;
    while(itr_sessions < PCDB_MaxSearchSessions)  {
        client_handle = PCDB_GET_CLIENT_HANDLE(pSearchSsn->hSessionHandle);
        status = PCDB_CLIENT_GetClientContextParam(
                        &pclientContextInfo,client_handle);
        if(status == XSTATUS_OK)  {
            if(pclientContextInfo->sessionCount > 0)    {
                PCDB_CLIENT_FreeSearchSsnParams(pSearchSsn->hSessionHandle, XTRUE);
            }
			if(pclientContextInfo->updateSessionCount > 0)    {
                PCDB_CLIENT_FreeSearchSsnParams(pSearchSsn->hSessionHandle, XTRUE);
            }
			if(pclientContextInfo->retrieveSessionCount > 0)    {
                PCDB_CLIENT_FreeSearchSsnParams(pSearchSsn->hSessionHandle, XTRUE);
            }
        }
        pSearchSsn++;
        itr_sessions++;
    }
    status = XSTATUS_OK;
    XDEBUG_EXIT_POINT;
    if(ssnlockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(hPCDBSsnSemHndl);
    }
    if(clilockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(clientSemaphoreHandle);
    }
    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_CLIENT_GetProgramIdsFromResultList( 
                            _in_ PCDB_SESSION_HANDLE     session_handle,
                            _in_ SYSTEMUTIL_DLIST_List_t resultList,
                            _in_ XULONG 			     retrivel_index,
                            _in_out_ XULONG*             pNum_elems,
                            _in_out_ XPROGRAM_ID*        pProgram_ids,
                            _in_ const XULONG offset)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_GetProgramIdsFromResultList)

    XSTATUS                             pcdbStat = X_OK;
    XULONG								nodeCount = 0;
    PCDB_SEARCH_RESULT* 				nodeData = NULL;
    SYSTEMUTIL_DLIST_ListNode_t 		node = NULL;
    //XDEBUG_APIENTER_1(0u, "ENTRY: session_handle = 0x%08lx",session_handle);

    node = PCDB_ResultList_FirstNode(resultList);

    while(node != NULL)
    {
    	if(nodeCount == retrivel_index)
    	{
    		break;
    	}
    	node = PCDB_ResultList_NextNode(resultList, node);
    	nodeCount++;
    }
    nodeCount = 0;
    XERR_CHECK_RAISE((pNum_elems != NULL), pcdbStat, XSTATUS_INVALID_PARAMS);

    while((nodeCount != *pNum_elems) && (node != NULL))
    {
    	nodeData = (PCDB_SEARCH_RESULT*)PCDB_ResultList_NodeGet(node);
    	XERR_CHECK_RAISE((nodeData != NULL), pcdbStat, XSTATUS_ERROR_INVALID_MEMORY);

		XERR_CHECK_RAISE((pProgram_ids != NULL), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

		*pProgram_ids = nodeData->programId;
    	pProgram_ids++;
        
        /*session handle will be 0 for expanded results so no need to save the relevancy score*/
        if(0 != session_handle)
        {
            pcdbStat = PCDB_CLIENT_Prv_SaveShortInfo(session_handle, nodeData, (offset + nodeCount));    
            XERR_GO(pcdbStat == XSTATUS_OK);
        }

    	node = PCDB_ResultList_NextNode(resultList, node);
    	nodeCount++;
    }
    *pNum_elems = nodeCount;
    pcdbStat = XSTATUS_OK;

    //XDEBUG_APIEXIT_0(0u, "EXIT");

    XDEBUG_EXIT_POINT;
    return pcdbStat;
}
/*===========================================================================*/

XSTATUS PCDB_CLIENT_GetSearchSession(_in_ PCDB_SESSION_HANDLE sessionHandle,
								_out_ PCDB_SEARCH_SESSION **pSearchSsn)

{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_GetSearchSession)

    XSTATUS    status = XSTATUS_ERROR;		
    XUSHORT    sessionIndex = 0;

    //XDEBUG_APIENTER_1(0u, "ENTRY: session_handle = 0x%08lx",sessionHandle);
    sessionIndex = (XUSHORT)PCDB_GET_SESSION_INDEX(sessionHandle);
    XERR_CHECK_RAISE((PCDB_EVAL_SEARCH_INDEX(sessionIndex)), status, XSTATUS_ERROR);

    
    *pSearchSsn = &gPcdbSearchSessions[sessionIndex];
    status = XSTATUS_OK;

    //XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return status;
}


/*===========================================================================*/

XSTATUS	PCDB_CLIENT_ReadPvrStringFields(XULONG* preparedStatement,
                            PCDB_SEARCH_SESSION* pSearchSsn )

{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_ReadPvrStringFields)

    XSTATUS 					status = XSTATUS_OK;

    //XDEBUG_APIENTER_0(0u, "ENTRY");
	PCDB_CLIENT_Prv_FetchStringField(
                              (XUCHAR*)pSearchSsn->resElement.pvr_resultElement->event_name,
                              PCDB_CTLG_TABLE_EVENT_NAME,preparedStatement);
	PCDB_CLIENT_Prv_FetchStringField(
								  (XUCHAR*)pSearchSsn->resElement.pvr_resultElement->synopsis,
                              PCDB_CTLG_TABLE_EVENT_SYNOPSIS,preparedStatement);	
	PCDB_CLIENT_Prv_FetchStringField(
                              (XUCHAR*)pSearchSsn->resElement.pvr_resultElement->locEvent,
                              PCDB_CTLG_TABLE_XLOCATOR,preparedStatement);	
    PCDB_CLIENT_Prv_FetchStringField(
							  (XUCHAR*)pSearchSsn->resElement.pvr_resultElement->serviceName,
                              PCDB_CTLG_TABLE_SERVICE_NAME,preparedStatement);
	//XDEBUG_APIEXIT_0(0u, "EXIT");
    return status;	
}


/*===========================================================================*/

XSTATUS	PCDB_CLIENT_ReadLiveStringFields(XULONG* preparedStatement,
                            PCDB_SEARCH_SESSION* pSearchSsn )

{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_ReadLiveStringFields)

    XSTATUS 					status = XSTATUS_OK;
	
    //XDEBUG_APIENTER_0(0u, "ENTRY");
	PCDB_CLIENT_Prv_FetchStringField(
                              (XUCHAR*)pSearchSsn->resElement.live_resultElement->event_name,
                              PCDB_PCTLG_TABLE_EVENT_NAME,preparedStatement);
				
	PCDB_CLIENT_Prv_FetchStringField(
                              (XUCHAR*)pSearchSsn->resElement.live_resultElement->locEvent,
                              PCDB_PCTLG_TABLE_XLOCATOR,preparedStatement);	
	//XDEBUG_APIEXIT_0(0u, "EXIT");
    return status;	
}


/*===========================================================================*/

XSTATUS PCDB_CLIENT_ReadPvrIntegerFields(XULONG*              preparedStatement,        
                                      PCDB_SEARCH_SESSION* pSearchSsn )
{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_ReadPvrIntegerFields)
	
    XSTATUS 					status = XSTATUS_OK;
    //XDEBUG_APIENTER_0(0u, "ENTRY");

	status = PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->program_id,
                                           PCDB_CTLG_TABLE_PROG_ID,
                                           preparedStatement);
    XERR_GO(status == XSTATUS_OK);

	PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->gsrf,
                                           PCDB_CTLG_TABLE_GSRF, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->pcdb_booking_type),
                                           PCDB_CTLG_TABLE_BOOKING_TYPE, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->pcdb_base_type),
                                           PCDB_CTLG_TABLE_BASE_TYPE, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->pcdb_booking_source),
                                           PCDB_CTLG_TABLE_BOOKING_SOURCE, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->start_time,
                                           PCDB_CTLG_TABLE_START_TIME, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->pdlListPosition,
                                           PCDB_CTLG_TABLE_PDL_LIST_POSITION, preparedStatement); 
	PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->durationReal,
                                           PCDB_CTLG_TABLE_DURATION_REAL, preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->series_id,
                                           PCDB_CTLG_TABLE_SERIES_ID, preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->signuphandle_id,
                                           PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID, preparedStatement);    
    PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->criteria,
                                           PCDB_CTLG_TABLE_CRITERIA, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->extndCriteria,
                                           PCDB_CTLG_TABLE_EXTENDED_CRITERIA, preparedStatement);
    PCDB_CLIENT_Prv_FetchShortField(&pSearchSsn->resElement.pvr_resultElement->logical_channel_no,
                                           PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO,preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->download_endtime,
                                           PCDB_CTLG_TABLE_DOWNLOAD_END_TIME,preparedStatement);    
	PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->fed,
                                           PCDB_CTLG_TABLE_FED,preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.pvr_resultElement->end_time,
                                           PCDB_CTLG_TABLE_END_TIME,preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->record_status),
                                           PCDB_CTLG_TABLE_RECORD_STATUS,preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->download_status),
                                           PCDB_CTLG_TABLE_DOWNLOAD_STATUS,preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->reminder_status),
                                           PCDB_CTLG_TABLE_REMINDER_STATUS,preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->content_status),
                                           PCDB_CTLG_TABLE_CONTENT_STATUS,preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->content_type),
                                           PCDB_CTLG_TABLE_PDL_CONTENT_TYPE,preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->lang_code),
                                           PCDB_CTLG_TABLE_LANGUAGE_CODE,preparedStatement);    
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->synp_lang_code),
                                               PCDB_CTLG_TABLE_SYNP_LANG_CODE,preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->expiration_time),
                                           PCDB_CTLG_TABLE_EXPIRATION_TIME,preparedStatement);        
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->pdlResumeOrder),
                                           PCDB_CTLG_TABLE_PDL_RESUME_ORDER,preparedStatement);   
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->rec_start_time),
                                           PCDB_CTLG_TABLE_REC_START_TIME,preparedStatement);
	/*CSCuy05047: comment " this would be overriden in case the result is an actual group.*/
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.pvr_resultElement->group_Id),
                                           PCDB_CTLG_TABLE_GROUP_ID,preparedStatement);
#endif
 
    PCDB_CLIENT_ReadShortInfo(pSearchSsn->resElement.pvr_resultElement->program_id, pSearchSsn, XFALSE);
    XDEBUG_LOW_REPORT_7(0u,"program_id = %lu, Signup_id = %lu,gsrf = 0x%x,pcdb_booking_type = %u, pcdb_base_type = %u, pcdb_booking_source= %u, criteria info = %lu",
            pSearchSsn->resElement.pvr_resultElement->program_id,
            pSearchSsn->resElement.pvr_resultElement->signuphandle_id,
            pSearchSsn->resElement.pvr_resultElement->gsrf,
            pSearchSsn->resElement.pvr_resultElement->pcdb_booking_type,
            pSearchSsn->resElement.pvr_resultElement->pcdb_base_type,
            pSearchSsn->resElement.pvr_resultElement->pcdb_booking_source,
			pSearchSsn->resElement.pvr_resultElement->criteria);
    
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return status;	
}

/*===========================================================================*/
XSTATUS PCDB_CLIENT_ReadLiveIntegerFields(XULONG*              preparedStatement,        
                                      PCDB_SEARCH_SESSION* pSearchSsn )
{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_ReadLiveIntegerFields)
	
    XSTATUS 					status = XSTATUS_OK;
    //XDEBUG_APIENTER_0(0u, "ENTRY");

	status = PCDB_CLIENT_Prv_FetchIntegerField(&pSearchSsn->resElement.live_resultElement->program_id,
                                           PCDB_PCTLG_TABLE_PROG_ID,
                                           preparedStatement);
    XERR_GO(status == XSTATUS_OK);

	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.live_resultElement->gsrf),
                                           PCDB_PCTLG_TABLE_GSRF, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.live_resultElement->pcdb_booking_type),
                                           PCDB_PCTLG_TABLE_BOOKING_TYPE, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.live_resultElement->pcdb_base_type),
                                           PCDB_PCTLG_TABLE_BASE_TYPE, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.live_resultElement->pcdb_booking_source),
                                           PCDB_PCTLG_TABLE_BOOKING_SOURCE, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.live_resultElement->start_time),
                                           PCDB_PCTLG_TABLE_START_TIME, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.live_resultElement->criteria),
                                           PCDB_PCTLG_TABLE_CRITERIA, preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.live_resultElement->duration),
                                           PCDB_PCTLG_TABLE_DURATION,preparedStatement);
    PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.live_resultElement->reminder_status),
                                           PCDB_PCTLG_TABLE_REMINDER_STATUS,preparedStatement);
	PCDB_CLIENT_Prv_FetchIntegerField((XULONG*)(&pSearchSsn->resElement.live_resultElement->lang_code),
											   PCDB_PCTLG_TABLE_LANGUAGE_CODE,preparedStatement);
	PCDB_CLIENT_Prv_FetchShortField((XUSHORT*)(&pSearchSsn->resElement.live_resultElement->logical_channel_no),
                                           PCDB_PCTLG_TABLE_LOGICAL_CHANNEL_NO,preparedStatement);
			
		XDEBUG_LOW_REPORT_5(0u,"program_id = %lu, pcdb_booking_type = %u, pcdb_base_type = %u, pcdb_booking_source = %u, gsrf = %u",
            pSearchSsn->resElement.live_resultElement->program_id,
            pSearchSsn->resElement.live_resultElement->pcdb_booking_type,
            pSearchSsn->resElement.live_resultElement->pcdb_base_type,
            pSearchSsn->resElement.live_resultElement->pcdb_booking_source,
			pSearchSsn->resElement.live_resultElement->gsrf);
    
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return status;	
}
/*===========================================================================*/


XSTATUS PCDB_CLIENT_ReadPvrBlobFields(XULONG*              preparedStatement,        
                                   PCDB_SEARCH_SESSION* pSearchSsn )
{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_ReadPvrBlobFields)

    XSTATUS 					status = XSTATUS_OK;

    //XDEBUG_APIENTER_0(0u, "ENTRY");
	PCDB_CLIENT_Prv_FetchBlobField((XUCHAR*)&(pSearchSsn->resElement.pvr_resultElement->non_searchable_fields),
                              PCDB_CTLG_TABLE_NON_SEARCHABLE_FIELDS,preparedStatement);
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    return status;	
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_IsAnySearchInProgress(XUCHAR *bIsInProgress)
{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_IsAnySearchInProgress)

    XSTATUS                     status = XSTATUS_OK;
    XUSHORT                     pcdb_itr;
    PCDB_SEARCH_SESSION         *pSearchSsn = NULL;
    XSTATUS						lockStatus = XSTATUS_ERROR;	

    //XDEBUG_APIENTER_0(0u, "PCDB_CLIENT_IsAnySearchInProgress");

    XERR_CHECK_RAISE((bIsInProgress != NULL), status, XSTATUS_PARAM_ERROR);

    *bIsInProgress = XFALSE;

    
    for(pcdb_itr = 0; pcdb_itr < PCDB_MaxSearchSessions; pcdb_itr++)
    {
        pSearchSsn = &gPcdbSearchSessions[pcdb_itr];
        lockStatus = PCDB_Lock(pSearchSsn->hSsnSemHndl);
		if(pSearchSsn->eUsageStatus == PCDB_SESSION_STATUS_FREE)
		{
			if(lockStatus == XSTATUS_OK)
    		{
       			PCDB_Unlock(pSearchSsn->hSsnSemHndl);
				lockStatus = XSTATUS_ERROR;
    		}  
    		continue;
		}
		if((pSearchSsn->eUsageStatus == PCDB_SESSION_STATUS_CONTINUE) || 
			 (pSearchSsn->eUsageStatus == PCDB_SESSION_STATUS_START) ||
              (pSearchSsn->eUsageStatus == PCDB_SESSION_STATUS_STARTED))
        {
            XDEBUG_LOW_REPORT_1(0u,"bIsInProgress SESSION handle: 0x%08lx",
                                                pSearchSsn->hSessionHandle);
            *bIsInProgress = XTRUE;
			break;
        }
	    
    if(lockStatus == XSTATUS_OK)
    {
       PCDB_Unlock(pSearchSsn->hSsnSemHndl);
       lockStatus = XSTATUS_ERROR;
    }  
    }
    
 
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(pSearchSsn->hSsnSemHndl);
    }
    
    /*XDEBUG_APIEXIT_2(0u, "Search in Progress = %s, Status = %u", 
                ((*bIsInProgress == XTRUE)? "TRUE":"FALSE"), status);*/
    return status;
}


/*===========================================================================*\
 * Private Funcions
\*===========================================================================*/

PRVFUNC XSTATUS PCDB_CLIENT_Prv_SaveShortInfo(_in_ PCDB_SESSION_HANDLE sessionHandle,
                                              _in_out_ PCDB_SEARCH_RESULT*  searchResult,
                                              _in_ XULONG prog_id_index)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_SaveShortInfo)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*        pSearchSsn = NULL;
    PCDB_RESULT_SHORT_INFO*     pShortInfo = NULL;
    XUCHAR                      minNumCollapsedItemsForGroup = 0;

    //XDEBUG_APIENTER_1(0u, "ENTRY: session_handle = 0x%08lx",sessionHandle);
    status = PCDB_CLIENT_GetSearchSession(sessionHandle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);
    
    if(pSearchSsn->pShortInfo != NULL)
    {
        pShortInfo = pSearchSsn->pShortInfo;
        pShortInfo += prog_id_index;
        
        pShortInfo->programId = searchResult->programId;
        if(PCDB_INVALID_RELEVANCY_SCORE != searchResult->relScore)  {
            pShortInfo->relScore = searchResult->relScore;
        }
        else {
            pShortInfo->relScore = 0;       /*set invalid relevancy to 0*/
        }

        if(XTRUE == PCDB_GroupSingleSeriesEpisode)   {
            /* If group is required for single episode, 
             *  - minNumCollapsedItems is one
             */
            minNumCollapsedItemsForGroup = 1;
        }
        else   {
            /* If group is not required for single episode, 
             *  - minNumCollapsedItems is two
             */
            minNumCollapsedItemsForGroup = 2;
        }

        if(minNumCollapsedItemsForGroup <= searchResult->numCollapsedItems)   { 
            pShortInfo->bIsCollapsed = PCDB_TRUE_CHAR;
            pShortInfo->numberOfViewed = searchResult->numOfViewedItems;
            pShortInfo->numberOfCollapsed = searchResult->numCollapsedItems;          
        }
        else    {
            pShortInfo->bIsCollapsed = PCDB_FALSE_CHAR;
        }

        pShortInfo->logical_channel_no = searchResult->logical_channel_no;
        pShortInfo->group_id = searchResult->groupId;
        pShortInfo->groupType = searchResult->groupType;
    }
    status = XSTATUS_OK;

    //XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return status;
}

/*===========================================================================*/

PRVFUNC XSTATUS	PCDB_CLIENT_Prv_AllocateFreeSlotForClient(_out_ PCDB_CLIENT_HANDLE *pClient_handle)
{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_AllocateFreeSlotForClient)
		
	PCDB_CLIENT_HANDLE 						clientSlot = 0;
	XSTATUS									status = XSTATUS_ERROR;
	PCDB_CLIENT_CONTEXT_PARAM 				*pclientContextInfo;
    //XDEBUG_APIENTER_0(0u, "ENTRY");

	while(clientSlot < PCDB_MaxSupportedClients)
	{
	    pclientContextInfo = &gPcdbClientContextInfo[clientSlot];
		if(pclientContextInfo->clientState == PCDB_CLIENT_STATE_FREE)
		{
			*pClient_handle = clientSlot+1;
			pclientContextInfo->clientState = PCDB_CLIENT_STATE_IN_USE;
			status = XSTATUS_OK;
			break;
		}
        clientSlot++;
	}
    //XDEBUG_APIEXIT_0(0u, "EXIT");
    return status;	
}

/*===========================================================================*/
PRVFUNC XSTATUS PCDB_CLIENT_Prv_FreeSearchSsn(_in_ PCDB_SEARCH_SESSION* pSearchSsn)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_FreeSearchSsn) 

    XSTATUS            		status = XSTATUS_ERROR;
       XSTATUS                                   dbStat = XSTATUS_ERROR;
       XCHAR	                                   tempQuery[PCDB_DB_STMT_LEN] = {'\0'};
       XUSHORT                                   queryLen = 0;
    XULONG*     dbHandle = NULL;

    //XDEBUG_APIENTER_0(0u, "ENTRY");

	pSearchSsn->pcdbStartClientData	= PCDB_INVALID_CLIENT_USER_DATA;
	pSearchSsn->pcdbStopClientData = PCDB_INVALID_CLIENT_USER_DATA;
	pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_FREE;
		
	if(pSearchSsn->pLastPreparedStatement != NULL)
    {
        PCDB_DB_Finalize(pSearchSsn->pLastPreparedStatement);
        pSearchSsn->pLastPreparedStatement = NULL;
	}
	pSearchSsn->bIsSearchAlive = XFALSE;
    
    if(NULL != pSearchSsn->pSearchParam)
    {
    	status = PCDB_Utils_FreeParam(pSearchSsn->pSearchParam); 
        pSearchSsn->pSearchParam = NULL;
        XERR_GO(status == XSTATUS_OK);
    }

    if(NULL != pSearchSsn->pInputString)
    {
        PCDB_Free(pSearchSsn->pInputString); 
        pSearchSsn->pInputString = NULL;
    }
    
	if(pSearchSsn->pstSearchResultList.pResultList != NULL)
	{
        /*yet to do destroy the list as well*/
        status = PCDB_Utils_ResultList_Free(pSearchSsn->pstSearchResultList.pResultList);
        XERR_GO(status == XSTATUS_OK);
        pSearchSsn->pstSearchResultList.pResultList = NULL;
	}
	if(PCDB_INVALID_SESSION_HANDLE != pSearchSsn->hSessionHandle) {
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
       if(0 != (pSearchSsn->session_flags & PCDB_SESSION_FLAG_OFFLINE_CACHED))  {
           XDEBUG_LOW_REPORT_2(0u,"PCDB_ReleaseSession (b4)<MAX_OFCSsn:%u>,<curr count:%u>",
                               PCDB_NumOfflineCacheSessions,(offline_Cache_ssn_count));
           /*Finalize offline cache table statement*/
           if(NULL != pSearchSsn->pOfflineCachetableStmt)  {
               dbStat = PCDB_DB_Finalize(pSearchSsn->pOfflineCachetableStmt);
               if(dbStat != XSTATUS_OK)   {
                   XDEBUG_ERROR_3(0u, "Offline stmt(%lu) Finalize error stat %d for table %s",
                   pSearchSsn->pOfflineCachetableStmt, dbStat, pSearchSsn->cachetable_nM);
               }
               else {
                   XDEBUG_LOW_REPORT_2(0u,"Offline stmt(%lu) Finalized for table %s", pSearchSsn->pOfflineCachetableStmt, pSearchSsn->cachetable_nM);
               }
               pSearchSsn->pOfflineCachetableStmt = NULL;

           }
           queryLen = sprintf((char*)tempQuery,"drop table if exists %s;", pSearchSsn->cachetable_nM);
           dbStat = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &dbHandle);
           // this was tried for sync up delay,,, never worked
		   //DBENGINE_API_BusyTimeout(dbHandle, 100);
           XERR_CHECK_RAISE((dbStat == XSTATUS_OK), status, XSTATUS_ERROR);            
           dbStat = PCDB_QueryDB(dbHandle, tempQuery, NULL, NULL, NULL);
           if(dbStat != XSTATUS_OK)   {
               XDEBUG_ERROR_2(0u, "OFFLINE Cache table(%s) Drop Failed\"%s\"",pSearchSsn->cachetable_nM, PCDB_DbErrMsg(dbHandle));
           }
           else {
               XDEBUG_LOW_REPORT_1(0u,"OFFLINE Cache table (%s) Dropped",pSearchSsn->cachetable_nM);
           }
           offline_Cache_ssn_count--;
       }
#endif
       memset((char*)tempQuery,0,PCDB_DB_STMT_LEN);
       queryLen = sprintf((char*)tempQuery, 
                     "DROP INDEX if exists idx_%x;", 
                     ((unsigned int)(pSearchSsn->hSessionHandle)));
       if(queryLen != 0)  {
           if(NULL == dbHandle)    {
               dbStat = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &dbHandle);
               XERR_CHECK_RAISE((dbStat == XSTATUS_OK), status, XSTATUS_ERROR);
           }
           dbStat = PCDB_QueryDB(dbHandle,tempQuery, NULL, NULL, NULL);
           if(dbStat != XSTATUS_OK)   {
               XDEBUG_ERROR_2(0u, "INDEX idx_%x table Drop Failed \"%s\"",
                               ((unsigned int)(pSearchSsn->hSessionHandle)),PCDB_DbErrMsg(dbHandle));
           }
           else {
               XDEBUG_LOW_REPORT_1(0u,"INDEX idx_%x dropped",
                               ((unsigned int)(pSearchSsn->hSessionHandle)));
           }
       }
	}
	if(pSearchSsn->resElement.pvr_resultElement != NULL)
	{
		PCDB_Free(pSearchSsn->resElement.pvr_resultElement);
		pSearchSsn->resElement.pvr_resultElement = NULL;
	}
    
    if(pSearchSsn->pShortInfo != NULL)
    {
        PCDB_Free(pSearchSsn->pShortInfo);
		pSearchSsn->pShortInfo = NULL;
    }
    pSearchSsn->collapseRelScore = PCDB_INVALID_RELEVANCY_SCORE;

    pSearchSsn->numElementsRetrieved = 0;
    pSearchSsn->groupType = PCDB_GROUP_TYPE_UNDEF;
    pSearchSsn->bIsCollapsed = XFALSE;
    pSearchSsn->bIsRelevencySortEnabled = XFALSE;
    pSearchSsn->bIsStartTimeAscSortEnabled = XFALSE;
    pSearchSsn->string_field_flags = 0;
    /*reset at the end only please*/
    pSearchSsn->session_flags = (XULONG)0;

#ifdef PERFORMANCE_MEASUREMENT
	memset(&pSearchSsn->searchStartTime,0,sizeof(struct timeval));
	memset(&pSearchSsn->searchEndTime,0,sizeof(struct timeval));
	memset(&pSearchSsn->retrieveResultStartTime,0,sizeof(struct timeval));
	memset(&pSearchSsn->retrieveResultEndTime,0,sizeof(struct timeval));
#endif
	
    status = XSTATUS_OK;

    //XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return status;
}



/*===========================================================================*/

PRVFUNC XSTATUS PCDB_CLIENT_Prv_FreeClientContextParams(PCDB_CLIENT_HANDLE client_handle)
{
	XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_FreeClientContextParams)

	XSTATUS							status = XSTATUS_ERROR;
	PCDB_CLIENT_CONTEXT_PARAM 		*pclientContextInfo = NULL;
    XULONG                          itr = 0;
    XULONG                          itr_sessions = 0;
    PCDB_SEARCH_SESSION*            pSearchSsn;
    XSTATUS	                        ssnlockStatus = XSTATUS_ERROR;
    XULONG                          total_SsnCount = 0;
    //XDEBUG_APIENTER_0(0u, "ENTRY");
    pSearchSsn = &(gPcdbSearchSessions[0]);

	status = PCDB_CLIENT_GetClientContextParam(&pclientContextInfo,client_handle);	
	XERR_GO(status == XSTATUS_OK);

	if((pclientContextInfo->sessionCount != 0) || (pclientContextInfo->updateSessionCount != 0) || (pclientContextInfo->retrieveSessionCount != 0))  {
        ssnlockStatus  = PCDB_Lock(hPCDBSsnSemHndl);
        XERR_GO(ssnlockStatus  == XSTATUS_OK);
        total_SsnCount = (pclientContextInfo->sessionCount + pclientContextInfo->updateSessionCount + pclientContextInfo->retrieveSessionCount);
        for(itr = total_SsnCount; itr > 0; itr--) {
             itr_sessions = 0;
            while(itr_sessions < PCDB_MaxSearchSessions)  {
                if(client_handle == PCDB_GET_CLIENT_HANDLE(pSearchSsn->hSessionHandle)) {
                    PCDB_CLIENT_FreeSearchSsnParams(pSearchSsn->hSessionHandle, XTRUE);
                }
                pSearchSsn++;
                itr_sessions++;
            }
        }
	}
        
	
	memset(pclientContextInfo, 0, sizeof(PCDB_CLIENT_CONTEXT_PARAM));
	pclientContextInfo->clientState = PCDB_CLIENT_STATE_FREE;

    //XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    return status;	
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_ReadLiveShortInfo(XPROGRAM_ID program_id,
                                          PCDB_SEARCH_SESSION* pSearchSsn,
                                          XBOOL          bCacheOfflineTbl)       
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_ReadLiveShortInfo)

    XSTATUS 	             status = XSTATUS_ERROR;
    XUSHORT                  loop = 0;
    PCDB_RESULT_SHORT_INFO*  pshort_info = NULL;
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    XSTATUS					 dbStat = XSTATUS_ERROR;
    XCHAR                   tempQuery[PCDB_DB_STMT_LEN] = {'\0'};
    XUSHORT                 queryLen = 0;
    XULONG*                 pOfflineCachetableStmt = NULL;
    XUCHAR*               tmpStr = NULL;
    XSTATUS					 dbPrep_Stat = XSTATUS_ERROR;
    XSTATUS                  db_lockStatus = XSTATUS_ERROR; 
    XULONG*                  dbHandle = NULL;
#endif    
    //XDEBUG_APIENTER_0(0u, "ENTRY");

    if(NULL != pSearchSsn)
    {
        pshort_info = pSearchSsn->pShortInfo;
    }

    if(pshort_info != NULL)
    {
        for(loop = 0;loop < pSearchSsn->numElementsRetrieved; loop++)
        {
            if(program_id == pshort_info->programId)
            {		
                pSearchSsn->resElement.live_resultElement->relScore = pshort_info->relScore;
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
                if(bCacheOfflineTbl == XTRUE)   {
                    queryLen = sprintf((char*)tempQuery,
                                       "SELECT * from offline_cache_tbl_%d WHERE pId = %d;", 
                                        pSearchSsn->hSessionHandle,
                                        program_id);
                    db_lockStatus = PCDB_Lock(dbSemaphoreHandle);

                    dbPrep_Stat = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &dbHandle);
					XERR_CHECK_RAISE((dbPrep_Stat == XSTATUS_OK), status, XSTATUS_ERROR);

                    dbPrep_Stat = PCDB_PrepareDBStmt(dbHandle, tempQuery, 
                                queryLen, &pOfflineCachetableStmt, (void*)0);
                    XERR_CHECK_RAISE((dbPrep_Stat == XSTATUS_OK), status, XSTATUS_PCDB_DB_EXEC_ERROR);
                    
                    status = PCDB_StepDBStmt(pOfflineCachetableStmt);
                    XERR_CHECK_RAISE((status == XSTATUS_PCDB_DB_ROW_FETCHED), status, XSTATUS_NOT_IN_DB);

                    dbStat = PCDB_ReadColumnString(pOfflineCachetableStmt,
                                                   (PCDB_OFFLINE_CACHE_FLD_ENAME -1), 
                                                   &tmpStr );
                    if(dbStat != XSTATUS_OK)    {
                        XDEBUG_LOW_REPORT_0(0u, "Fetching Event Name from cache table failed");
                    }
                    else if(NULL != tmpStr ){
                        strncpy((char*)pSearchSsn->resElement.live_resultElement->event_name,(char*)tmpStr ,PCDB_MAX_EVENT_NAME_LENGTH);
                    }
                    
                    dbStat = PCDB_ReadColumnInt(pOfflineCachetableStmt,
                                                (PCDB_OFFLINE_CACHE_FLD_CHNO -1), 
                                                &pSearchSsn->resElement.live_resultElement->logical_channel_no);
                    if(dbStat != XSTATUS_OK)    {
                        XDEBUG_LOW_REPORT_0(0u, "Fetching Channel NO from cache table failed");
                    }
                    XDEBUG_LOW_REPORT_2(0u, "<GOT>:Ename (%s), channel no (%d)",
                    pSearchSsn->resElement.live_resultElement->event_name,
                    pSearchSsn->resElement.live_resultElement->logical_channel_no);

                    PCDB_StepDBStmt(pOfflineCachetableStmt);
                    PCDB_ResetDBStmt(pOfflineCachetableStmt);
                }
#endif                 
                break;
            }
            pshort_info++;
        }
    } 
    
    //XDEBUG_APIEXIT_0(0u, "EXIT");
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
XDEBUG_EXIT_POINT;
    if((NULL != pOfflineCachetableStmt) && (dbPrep_Stat == XSTATUS_OK) ) {
        PCDB_DB_Finalize(pOfflineCachetableStmt);
    }
    if(XSTATUS_OK == db_lockStatus) {
         db_lockStatus = PCDB_Unlock(dbSemaphoreHandle);
    }
#endif
    status = XSTATUS_OK;
    return status;	
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_CLIENT_ReadShortInfo(XPROGRAM_ID program_id,
                                          PCDB_SEARCH_SESSION* pSearchSsn,
                                          XBOOL          bCacheOfflineTbl)       
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_ReadShortInfo)

    XSTATUS 	             status = XSTATUS_ERROR;
    XUSHORT                  loop = 0;
    PCDB_RESULT_SHORT_INFO*  pshort_info = NULL;
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    XSTATUS					 dbStat = XSTATUS_ERROR;
    XCHAR                    tempQuery[PCDB_DB_STMT_LEN] = {'\0'};
    XUSHORT                  queryLen = 0;
    XULONG*                  pOfflineCachetableStmt = NULL;
    XULONG				     *ctlgDbHndl = NULL;
    XUCHAR*                  tmpStr = NULL;
    XSTATUS					 dbPrep_Stat = XSTATUS_ERROR;
    XSTATUS                  db_lockStatus = XSTATUS_ERROR; 
#endif
    //XDEBUG_APIENTER_0(0u, "ENTRY");

    if(NULL != pSearchSsn)
    {
        pshort_info = pSearchSsn->pShortInfo;
    }

    if(pshort_info != NULL)
    {
        for(loop = 0;loop < pSearchSsn->numElementsRetrieved; loop++)
        {
            if(program_id == pshort_info->programId)
            {
                pSearchSsn->resElement.pvr_resultElement->relScore = pshort_info->relScore;
                pSearchSsn->resElement.pvr_resultElement->bIsCollapsed = pshort_info->bIsCollapsed;
                pSearchSsn->resElement.pvr_resultElement->numberOfViewed = pshort_info->numberOfViewed;
                pSearchSsn->resElement.pvr_resultElement->numberOfCollapsed = pshort_info->numberOfCollapsed;			
				if(PCDB_TRUE_CHAR == pshort_info->bIsCollapsed)
				{	
				    switch(pshort_info->groupType) {
                        case PCDB_GROUP_TYPE_SERIES_ID:
                            pSearchSsn->resElement.pvr_resultElement->series_id = pshort_info->group_id;
                            break;

                        case PCDB_GROUP_TYPE_PRIME_TIME:
                            pSearchSsn->resElement.pvr_resultElement->logical_channel_no = pshort_info->logical_channel_no;
                            break;

#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
                        case PCDB_GROUP_TYPE_PRESENTATION:
                        case PCDB_GROUP_TYPE_SHOW:  
                        case PCDB_GROUP_TYPE_VOD_SERIES:
                        case PCDB_GROUP_TYPE_SERIES_NAME:
                            pSearchSsn->resElement.pvr_resultElement->group_Id = pshort_info->group_id;
                            break;
#endif	
                        case PCDB_GROUP_TYPE_SIGNUP_ID: 
    						pSearchSsn->resElement.pvr_resultElement->signuphandle_id = pshort_info->group_id;
                            break;
                        default:
                            break;
					 }
                    
                    if(PCDB_GROUP_TYPE_VOD_SERIES == pshort_info->groupType) {
                        /*PCDB_GROUP_TYPE_VOD_SERIES is internally used by PCDB to avoid
                        matching lienar sereisIDs with vod's generaterd group ID in Fetch Result(pcdb_search.c)*/
                        pSearchSsn->resElement.pvr_resultElement->group_Type = PCDB_GROUP_TYPE_SERIES_ID;
                    }
                    else {
                        pSearchSsn->resElement.pvr_resultElement->group_Type = pshort_info->groupType;
                    }
				}
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
                if(bCacheOfflineTbl == XTRUE)   {
                    queryLen = sprintf((char*)tempQuery,
                                       "SELECT * from offline_cache_tbl_%d WHERE pId = %d;", 
                                        pSearchSsn->hSessionHandle,
                                        program_id);

                    status = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &ctlgDbHndl);
					XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
                    db_lockStatus = PCDB_Lock(dbSemaphoreHandle);

                    dbPrep_Stat = PCDB_PrepareDBStmt(ctlgDbHndl, tempQuery, 
                                queryLen, &pOfflineCachetableStmt, (void*)0);
                    XERR_CHECK_RAISE((dbPrep_Stat == XSTATUS_OK), status, XSTATUS_PCDB_DB_EXEC_ERROR);
                    
                    status = PCDB_StepDBStmt(pOfflineCachetableStmt);
                    XERR_CHECK_RAISE((status == XSTATUS_PCDB_DB_ROW_FETCHED), status, XSTATUS_NOT_IN_DB);

                    dbStat = PCDB_ReadColumnString(pOfflineCachetableStmt,
                                                   (PCDB_OFFLINE_CACHE_FLD_ENAME -1), 
                                                   &tmpStr );
                    if(dbStat != XSTATUS_OK)    {
                        XDEBUG_LOW_REPORT_0(0u, "Fetching Event Name from cache table failed");
                    }
                    else if(NULL != tmpStr ){
                        strncpy((char*)pSearchSsn->resElement.pvr_resultElement->event_name,
                                        (char*)tmpStr ,PCDB_MAX_EVENT_NAME_LENGTH);
                    }
                    dbStat = PCDB_ReadColumnString(pOfflineCachetableStmt,
                                                   (PCDB_OFFLINE_CACHE_FLD_SERVICE_NAME-1), 
                                                   &tmpStr  );
                    if(dbStat != XSTATUS_OK)    {
                        XDEBUG_LOW_REPORT_0(0u, "Fetching ServiceName from cache table failed");
                    }
                    else if(NULL != tmpStr ){
                        strncpy((char*)pSearchSsn->resElement.pvr_resultElement->serviceName,
                                        (char*)tmpStr,PCDB_MAX_CHANNEL_NAME_LENGTH);
                    }
                    
                    dbStat = PCDB_ReadColumnInt(pOfflineCachetableStmt,
                                                (PCDB_OFFLINE_CACHE_FLD_CHNO -1), 
                                                &pSearchSsn->resElement.pvr_resultElement->logical_channel_no);
                    if(dbStat != XSTATUS_OK)    {
                        XDEBUG_LOW_REPORT_0(0u, "Fetching Channel NO from cache table failed");
                    }
                    XDEBUG_LOW_REPORT_3(0u, "<GOT>:Ename (%s),Serv Name(%s), channel no (%d)",
                        pSearchSsn->resElement.pvr_resultElement->event_name,
                        pSearchSsn->resElement.pvr_resultElement->serviceName,
                        pSearchSsn->resElement.pvr_resultElement->logical_channel_no);

                    PCDB_StepDBStmt(pOfflineCachetableStmt);
                    PCDB_ResetDBStmt(pOfflineCachetableStmt);
                }
#endif                 
                break;
            }
            pshort_info++;
        }
    }
    else /*this call happens from expand resutls*/
    {
        pSearchSsn->resElement.pvr_resultElement->relScore = pSearchSsn->collapseRelScore; 
        pSearchSsn->resElement.pvr_resultElement->bIsCollapsed = PCDB_FALSE_CHAR;
    }
    
    //XDEBUG_APIEXIT_0(0u, "EXIT");
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
XDEBUG_EXIT_POINT;
    if((NULL != pOfflineCachetableStmt) && (dbPrep_Stat == XSTATUS_OK) ) {
        PCDB_DB_Finalize(pOfflineCachetableStmt);
    }
    if(XSTATUS_OK == db_lockStatus) {
         db_lockStatus = PCDB_Unlock(dbSemaphoreHandle);
    }
#endif
    status = XSTATUS_OK;
    return status;	
}

/*===========================================================================*/

PRVFUNC XSTATUS PCDB_CLIENT_Prv_FetchIntegerField(XULONG* ptrInt,
					PCDB_CTLG_TABLE_FIELDS catField,XULONG* prprdStmnt)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_FetchIntegerField)

    XSTATUS 	status = XSTATUS_ERROR;

    //XDEBUG_APIENTER_1(0u, "ENTRY: catField = %d", catField);
    status =    PCDB_ReadColumnInt(prprdStmnt, catField-1, ptrInt);
    if(status != XSTATUS_OK)
    {
        *ptrInt = XSTATUS_INVALID_PARAMS;
    }
    //XDEBUG_APIEXIT_2(0u, "EXIT : catField (%d) val is = %lu", catField, *ptrInt);
    return status;
}

/*===========================================================================*/

PRVFUNC XSTATUS PCDB_CLIENT_Prv_FetchShortField(XUSHORT* ptrInt,
					PCDB_CTLG_TABLE_FIELDS catField,XULONG* prprdStmnt)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_FetchShortField)

    XSTATUS 	status = XSTATUS_ERROR;
    XULONG      tempInt = 0;

    //XDEBUG_APIENTER_1(0u, "ENTRY: catField = %d", catField);
    status =    PCDB_ReadColumnInt(prprdStmnt, catField-1, &tempInt);
    if(status != XSTATUS_OK)
    {
        *ptrInt = XSTATUS_INVALID_PARAMS;
    }
    else {
        *ptrInt = (XUSHORT)tempInt;
    }
    //XDEBUG_APIEXIT_2(0u, "EXIT : catField (%d) val is = %lu", catField, *ptrInt);
    return status;
}

/*===========================================================================*/
PRVFUNC XSTATUS PCDB_CLIENT_Prv_FetchBlobField(
                                    XUCHAR* ptrBlob,
                        			PCDB_CTLG_TABLE_FIELDS catField,
                        			XULONG* prprdStmnt)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_FetchBlobField)

    XSTATUS 	status = XSTATUS_ERROR;
    XUCHAR 		*tempBlobData = NULL;

    //XDEBUG_APIENTER_1(0u, "ENTRY: catField = %d", catField);

    if(PCDB_CTLG_TABLE_NON_SEARCHABLE_FIELDS == catField)   {
        status =    PCDB_ReadColumnBlob(prprdStmnt, catField-1, &tempBlobData);
        if(status == XSTATUS_OK)	{
            memcpy((void*)ptrBlob,
                (void*)tempBlobData,
                sizeof(PCDB_SCHEMA_NON_SEARCHABLE_FIELDS));
        }
    }
    else  if(status != XSTATUS_OK)	{
        ptrBlob[0] = '\0';
    }
 
    //XDEBUG_APIEXIT_2(0u, "EXIT : catField (%d) val is = %d", catField, *ptrBlob);
    return status;
}

/*===========================================================================*/

PRVFUNC XSTATUS PCDB_CLIENT_Prv_FetchStringField(XUCHAR *ptrStr,
				PCDB_CTLG_TABLE_FIELDS catField,XULONG* prprdStmnt)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_FetchStringField)

    XSTATUS 			status = XSTATUS_ERROR;
    XUCHAR 				*tempStr = NULL;
    XULONG              stringMaxlen = 0;
    //XDEBUG_APIENTER_1(0u, "Table column no = %d", catField);

	status = PCDB_ReadColumnString(prprdStmnt,catField-1,&tempStr);
    /*curently assume that this API itself will not be called for fileds other than 
     event name and XLOCATOR in live mode:same as pvr mode enums*/
    switch(catField)    {
        case PCDB_CTLG_TABLE_EVENT_NAME:
            stringMaxlen = PCDB_MAX_EVENT_NAME_LENGTH;
            break;
        case PCDB_CTLG_TABLE_EVENT_SYNOPSIS:
            stringMaxlen = PCDB_MAX_EVENT_SYNOPSIS_LENGTH;
            break;
        case PCDB_CTLG_TABLE_XLOCATOR:
            stringMaxlen = PCDB_MAX_LOC_EVENT_LENGTH;
            break;
        case PCDB_CTLG_TABLE_SERVICE_NAME:
            stringMaxlen = PCDB_MAX_CHANNEL_NAME_LENGTH;
            break;
        default:
            break;
    }
	
    if((status == XSTATUS_OK) && (NULL != tempStr))
    {   
        memcpy((void*)ptrStr, (const void*)tempStr , stringMaxlen);
	}
	else	{
		ptrStr[0] = '\0';
        ptrStr[1] = '\0';
	}
    
    //XDEBUG_APIEXIT_1(0u, "String is = %15s...", ptrStr);
    return status;
}

/*===========================================================================*/

PRVFUNC XSTATUS PCDB_CLIENT_Prv_IncrementSessionCounter(PCDB_CLIENT_HANDLE client_handle, PCDB_SESSION_TYPE session_type)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_IncrementSessionCounter)

    XSTATUS 						status = XSTATUS_ERROR;
    XSTATUS 						lockStatus = XSTATUS_ERROR; 
    PCDB_CLIENT_CONTEXT_PARAM		*pclientContextInfo = NULL;

    //XDEBUG_APIENTER_1(0u, "ENTRY: client_handle = 0x%08lx",client_handle);

    lockStatus = PCDB_Lock(clientSemaphoreHandle);

    status = PCDB_CLIENT_GetClientContextParam(&pclientContextInfo,client_handle);
    XERR_GO(status == XSTATUS_OK);

	switch(session_type)
	{
		case PCDB_SESSION_TYPE_SEARCH:
			XERR_CHECK_RAISE((pclientContextInfo->pcdbClientInfo.max_sessions!= 
                            pclientContextInfo->sessionCount),status,X_ERROR);
    pclientContextInfo->sessionCount +=1;
			break;

		case PCDB_SESSION_TYPE_UPDATE:
			XERR_CHECK_RAISE((pclientContextInfo->pcdbClientInfo.max_update_sessions!= 
                            pclientContextInfo->updateSessionCount),status, X_ERROR);
			pclientContextInfo->updateSessionCount +=1;
			break;

		case PCDB_SESSION_TYPE_RETRIEVE:
			XERR_CHECK_RAISE((pclientContextInfo->pcdbClientInfo.max_retrieve_sessions!= 
                            pclientContextInfo->retrieveSessionCount),status, X_ERROR);
			pclientContextInfo->retrieveSessionCount +=1;
			break;

		default:
			break;

	}

    //XDEBUG_APIEXIT_1(0u, "EXIT: count = %lu", pclientContextInfo->sessionCount);
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(clientSemaphoreHandle);
    }
    return status;
}

/*===========================================================================*/
PRVFUNC XSTATUS PCDB_CLIENT_Prv_DecrementSessionCounter(PCDB_CLIENT_HANDLE client_handle, PCDB_SESSION_TYPE session_type)
{
    XDEBUG_DEFINE_FUNC(PCDB_CLIENT_Prv_DecrementSessionCounter)

    XSTATUS 						status = XSTATUS_ERROR;
    XSTATUS 						lockStatus = XSTATUS_ERROR; 
    PCDB_CLIENT_CONTEXT_PARAM		*pclientContextInfo = NULL;

    //XDEBUG_APIENTER_1(0u, "ENTRY: client_handle = 0x%08lx",client_handle);
    lockStatus = PCDB_Lock(clientSemaphoreHandle);

    status = PCDB_CLIENT_GetClientContextParam(&pclientContextInfo,client_handle);
    XERR_GO(status == XSTATUS_OK);

	switch(session_type)
	{
		case PCDB_SESSION_TYPE_SEARCH:
    XERR_CHECK_RAISE((0 != pclientContextInfo->sessionCount),status,X_ERROR);
    pclientContextInfo->sessionCount -=1;
			break;

		case PCDB_SESSION_TYPE_UPDATE:
			XERR_CHECK_RAISE((0 != pclientContextInfo->updateSessionCount),status,X_ERROR);
			pclientContextInfo->updateSessionCount -=1;
			break;

		case PCDB_SESSION_TYPE_RETRIEVE:
			XERR_CHECK_RAISE((0 != pclientContextInfo->retrieveSessionCount),status,X_ERROR);
			pclientContextInfo->retrieveSessionCount -=1;
			break;

		default:
			break;

	}

    //XDEBUG_APIEXIT_1(0u, "EXIT: count = %lu", pclientContextInfo->sessionCount);
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(clientSemaphoreHandle);
    }
    return status;
}

/*===========================================================================*/



