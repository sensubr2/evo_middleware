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
*  Task/Module Name    		 : PCDBIF
*  File Name           			 :pcdbif.c
*  Author              				 : Jithendra Devegowda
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

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI/SHIM Includes */
#include "hditype.h"
#include "hdimodem.h"

/* api includes */
#include "apitype.h"
#include "apiofs.h"

/* project include files */
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"
#include "pcdb_db.h"
#include "pcdb_version.h"
#include "dbengine_api.h"

#include "pwrap_ctlg.h"
#include "pcdb_xtvinit.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PCDB_INVALID_RESULT_VALUE			0

extern XUCHAR*              update_schema_table_name;

XDEBUG_DEFINE_FILE("pcdbIF.c", PCDB);

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XCATHANDLE      PCDB_CatalogHandle;
static XBOOL XPcdbIsActive = XFALSE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/

XSTATUS PCDB_Init(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_Init) 

#ifdef XTVSER_FEATURE_TMPFS_SUPPORT
#ifdef FEATURE_TMPFS_PARTITIONS_SUPPORT
    STORAGE_PARTITIONS_INFO partition_info;
    uint32_t mount_flag = FS_MOUNT_OPTION_NONE;
    FS_MOUNT_OPTIONS_INFO mount_data;
#endif
#endif

	XSTATUS	status = XSTATUS_ERROR;
 
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
	status = XDEBUG_REGISTER(PCDB, XFALSE, NORMAL_DEBUG,PCDB_VERSION, XDEBUG_UNIT_TEST_NONE);
#else
	status = XDEBUG_REGISTER(PCDB, XTRUE, NORMAL_DEBUG,PCDB_VERSION, XDEBUG_UNIT_TEST_NONE);
#endif
	if (status != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "PCDB_Init: XDEBUG_REGISTER failed (status = %d)",  status);
		status = XSTATUS_OK;
    }

    XDEBUG_APIENTER_0(0u, "ENTRY");
    
    status = PCDB_InitSemaphores();
    XERR_GO(status == XSTATUS_OK);

    PCDB_initConfig();

#ifdef XTVSER_FEATURE_TMPFS_SUPPORT
#ifdef FEATURE_TMPFS_PARTITIONS_SUPPORT
    /* Mount the tmpfs */
    memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
    partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;
    /* as of now only device type is sufficient, so other fields are not updated */
    /* partition_info.dev_name_info.device_name = 
    partition_info.dev_name_info.dev_name_len = 
    partition_info.features = 
    partition_info.power_state = 
    partition_info.sector_count = 
    partition_info.sector_size = */

    mount_flag = FS_MOUNT_READ_WRITE;

    memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));

    strncpy(mount_data.size, (const char *)PCDB_tmpfs_partition_size,MAX_FS_MOUNT_OPTION_INFO_LENGTH);
    mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;
    status = APIMountStoragePartition(PCDB_DbPath, &partition_info, mount_flag, &mount_data);

    XERR_GO(status == XSTATUS_OK);
#endif
#endif /* XTVSER_FEATURE_TMPFS_SUPPORT */

    status = PCDB_CLIENT_AllocClientsAndSessions();
    XERR_GO(status == XSTATUS_OK);    

    status = PCDB_CLIENT_InitClients();
    XERR_GO(status == XSTATUS_OK);

    status = PCDB_CLIENT_InitSearchSessions();
    XERR_GO(status == XSTATUS_OK);

    /*Initialize DList Suite*/
    PCDB_ResultList_InitSuite();

    PCDB_InitDBHandle_List();
	
    XPcdbIsActive = XFALSE;
    
    status = PCDB_SetTimerFunction();

    XDEBUG_EXIT_POINT;
	
    XDEBUG_APIEXIT_0(0u,"EXIT");
    return status;
}

/*===========================================================================*/

XSTATUS PCDB_Run ( void )
{
    XDEBUG_DEFINE_FUNC(PCDB_Run)

    XSTATUS				status = XSTATUS_ERROR;	
    XMSG				msg;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    memset(&msg, 0, sizeof(XMSG));
	
    SYSTEMSTRING_Init(); /* TODO: why do you need to put this here call it only once
                            Note: system string has internal handling.*/

    /*PCDB is set to initialized here*/
    status = PCDB_CreateTask();
    XERR_GO(status == XSTATUS_OK);

    #ifndef XTVSER_FEATURE_NO_INTERNAL_DISK

	/* Init XCatalog and XClient */
	status = PCDB_InitPvrResources();
	XERR_GO(status == XSTATUS_OK);

    msg.type = PCDB_EVENT_POPULATE_DATABASE;
    msg.msg_class = XTVSER_MSG_CLASS;
    	
    status = PCDB_SendMessage(&msg);
    XERR_GO(status == XSTATUS_OK);
    #endif

    XPcdbIsActive = XTRUE;
    status = XSTATUS_OK;

    XDEBUG_EXIT_POINT;

    XDEBUG_APIEXIT_0(0u,"EXIT");
    return status;
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_EnterMode(
							_in_ XSYSTEM_MODE_BITMASK		mode,
							_in_ XSYSTEM_MODE_ACTION 		action,
							_in_ XINIT_CHANGE_MODE_CALLBACK cb,
							_in_ XULONG						tag)
{
	
    XDEBUG_DEFINE_FUNC(PCDB_EnterMode)

    XSTATUS status = XSTATUS_ERROR;
    XMSG    msg;
    XDEBUG_APIENTER_1(0u, "ENTRY XSYSTEM Mode = %d", mode);

	/*Notify PCDB Clients about DB unavailable status*/
	status = PCDB_CLIENT_DBStatNotify(PCDB_DB_STATUS_REBUILDING_DB);
	XERR_GO(status == XSTATUS_OK);

    msg.type = PCDB_EVENT_FLUSH_SCHEMA;
	msg.msg_class = XTVSER_MSG_CLASS;
    
    switch (mode) 
    {
        case SYSTEM_MODE_LIVE_ONLY:
            if ((action == E_XMODE_ACTION_RUN) && (XPcdbIsActive == XTRUE))
            {
                /*Terminate Sessions*/
				status = PCDB_CLIENT_Term_Active_Sessions();
				XERR_GO(status == XSTATUS_OK);
				/*Terminate DB*/
				pcdb_state = E_PCDB_INT_ST_DB_KILLED;
				msg.info.l[0] = PCDB_SCHEMA_TYPE_PVR;
				status = PCDB_SendMessage(&msg);	/*Flush PVR Schema*/
				XERR_GO(status == XSTATUS_OK);
				/*Terminate Pvr Resources*/				
                if(XTRUE == bIsPVR_Res_Initialized) {
                    status = PCDB_TermResources();
                    XERR_GO(status == XSTATUS_OK);
                    bIsPVR_Res_Initialized = XFALSE;
                }

				/*Initiate sessions again*/
				status = PCDB_CLIENT_InitSearchSessions();
				XERR_GO(status == XSTATUS_OK);
            }   
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
	            schema_table_name = liveTable;
				currentPcdbMode = PCDB_SYSTEM_MODE_LIVE;
				status = PCDB_InitLiveHandler();
				XERR_GO(status == XSTATUS_OK);
	            status = PCDB_Run(); 
#endif /*XTVSER_FEATURE_LIVE_DB_SUPPORT*/
            break;
        case SYSTEM_MODE_FULL_PVR:
        case SYSTEM_MODE_LIVE_AND_DB:
			if((action == E_XMODE_ACTION_RUN) && (XPcdbIsActive == XTRUE))
			{
				/*Terminate Sessions*/
				status = PCDB_CLIENT_Term_Active_Sessions();
				XERR_GO(status == XSTATUS_OK);
				/*Terminate DB*/
				pcdb_state = E_PCDB_INT_ST_DB_KILLED;
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT /*need not execute below , if reminder DB is not there*/
				msg.info.l[0] = PCDB_SCHEMA_TYPE_LIVE;
				status = PCDB_SendMessage(&msg);	/*Flush Live Schema*/
				XERR_GO(status == XSTATUS_OK);
				/*Terminate Live Resources*/				
                if(XTRUE == bIsLive_Res_Initialized)    {
                    status = PCDB_TermResources();
                    XERR_GO(status == XSTATUS_OK);
                    bIsLive_Res_Initialized = XFALSE;
                }
				
#endif                  
                
				/*Initiate sessions again*/
				status = PCDB_CLIENT_InitSearchSessions();
				XERR_GO(status == XSTATUS_OK);
			}

            schema_table_name = pvrTable;
			currentPcdbMode = PCDB_SYSTEM_MODE_PVR;
            status = PCDB_InitPVRHandler();
            XERR_GO(status == XSTATUS_OK);
            status = PCDB_Run();
            break;
    }    
	XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "PCDB_EnterMode finished stat=%d\n",status);

    XDEBUG_APIEXIT_0(0u,"EXIT");
    return  status;
		
}

/*===========================================================================*/


XSTATUS PCDB_Term(void)
{
	XDEBUG_DEFINE_FUNC(PCDB_Term)

    XSTATUS 	status = XSTATUS_ERROR;
    XMSG        msg;
	
    XDEBUG_APIENTER_0(0u, "ENTRY");

    msg.type = PCDB_EVENT_FLUSH_SCHEMA;
	msg.msg_class = XTVSER_MSG_CLASS;

	if((currentPcdbMode == PCDB_SYSTEM_MODE_PVR) && 
        (pcdb_state >= E_PCDB_INT_ST_PVRSCHEMA_READY) &&
        (pcdb_state < E_PCDB_INT_ST_PVRSCHEMA_FLUSHED))
	{
		msg.info.l[0] = PCDB_SCHEMA_TYPE_PVR;
		status = PCDB_SendMessage(&msg);	/*Flush PVR Schema*/
		XERR_GO(status == XSTATUS_OK);
	}

#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
	else if((currentPcdbMode == PCDB_SYSTEM_MODE_LIVE) && 
        (pcdb_state >= E_PCDB_INT_ST_LIVSCHEMA_READY) &&
        (pcdb_state < E_PCDB_INT_ST_LIVSCHEMA_FLUSHED))
	{
		msg.info.l[0] = PCDB_SCHEMA_TYPE_LIVE;
		status = PCDB_SendMessage(&msg);	/*Flush Live Schema*/
	    XERR_GO(status == XSTATUS_OK);
	}
#endif

    status = PCDB_TermDB();
	XERR_GO(status == XSTATUS_OK);

	status = PCDB_TermResources();
	XERR_GO(status == XSTATUS_OK);

    status = PCDB_CLIENT_TermSessions();
    XERR_GO(status == XSTATUS_OK);

    status = PCDB_CLIENT_TermClients();	
	XERR_GO(status == XSTATUS_OK);

    status = PCDB_DestroySemaphores();
	XERR_GO(status == XSTATUS_OK);

    XPcdbIsActive = XFALSE;

    XDEBUG_EXIT_POINT;
   
    XDEBUG_APIEXIT_0(0u,"EXIT");
    return status;

}
/*===========================================================================*/
void PCDB_PCAT_XCAT_SyncComplete_Notify( _in_ XBOOL bSyncSuccess)
{
    XDEBUG_DEFINE_FUNC(PCDB_PCAT_XCAT_SyncComplete_Notify)

#ifdef XTVSER_FEATURE_NO_INTERNAL_DISK

    XSTATUS status = XSTATUS_ERROR;
    XMSG msg;

    XDEBUG_APIENTER_0(0u, "ENTRY");

	if(bIsPVR_Res_Initialized == XFALSE)
	{
	/* Init XCatalog and XClient */
    	status = PCDB_InitPvrResources();
	    XERR_GO(status == XSTATUS_OK);
	}

    /*Currently irrespective of sync complete status, we go ahead populating the DB*/

    msg.type = PCDB_EVENT_POPULATE_DATABASE;
    msg.msg_class = XTVSER_MSG_CLASS;
    	
    status = PCDB_SendMessage(&msg);
    XERR_GO(status == XSTATUS_OK);

    XDEBUG_EXIT_POINT;
#endif

    XDEBUG_APIEXIT_0(0u,"EXIT");
}

/*===========================================================================*/


XSTATUS PCDB_RegisterClient ( _in_ PCDB_CLIENT *pClient, 
									_out_ PCDB_CLIENT_HANDLE *pClient_handle )
{
	XDEBUG_DEFINE_FUNC(PCDB_RegisterClient)
        
	XSTATUS		status = XSTATUS_ERROR;

	status = PCDB_CLIENT_AddClient(pClient,pClient_handle);
	XERR_GO(status == XSTATUS_OK);

	status = XSTATUS_OK;

    XDEBUG_EXIT_POINT;	
    
    XDEBUG_APIEXIT_0(0u,"EXIT");
    XDEBUG_LOW_REPORT_3(0u,"CLIENT REG(Status:%u): <%s> <Hndl:0x%x>",
                            status,pClient->client_name, *pClient_handle);
    return status;	
}


/*===========================================================================*/

XSTATUS PCDB_UnRegisterClient ( _in_ const PCDB_CLIENT_HANDLE client_handle )
{
    XDEBUG_DEFINE_FUNC(PCDB_UnRegisterClient)

    XSTATUS	 status = XSTATUS_ERROR;
    XDEBUG_APIENTER_0(0u, "ENTRY");
    status = PCDB_CLIENT_RemoveClient(client_handle);	

    XDEBUG_APIEXIT_0(0u, "EXIT");
    return status;
}

/*===========================================================================*/
/* Queries for all program ids from the NVM db and retrieves
   required information for each event one-by-one */
XSTATUS PCDB_PopulateLiveDatabase(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_PopulateLiveDatabase)
    XSTATUS                 status = X_ERROR;

	XDEBUG_APIENTER_0(0u,"ENTRY");
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
	{
		status = PCDB_PopulateLiveDBInternal();
	}
#endif
    XDEBUG_APIEXIT_1(0u,"return status %u", status);
    return status;
}
/*===========================================================================*/

XSTATUS PCDB_IsDBReady ( _out_ XBOOL *pIs_db_ready )
{
    XDEBUG_DEFINE_FUNC(PCDB_IsDBReady)

    XSTATUS		status = XSTATUS_OK;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    XERR_CHECK_RAISE((pIs_db_ready != NULL), status, XSTATUS_ERROR);
    *pIs_db_ready = bIs_PCDB_DB_Ready;

    XDEBUG_EXIT_POINT;
    
    XDEBUG_APIEXIT_2(0u, "return status %u(DB Ready = %u)", status, *pIs_db_ready);

    return status;	
}

/*===========================================================================*/
XSTATUS PCDB_CreateSession ( _in_ const PCDB_CLIENT_HANDLE client_handle,  
                             _out_ PCDB_SESSION_HANDLE *pSession_handle )
{
    XSTATUS		status = XSTATUS_ERROR;
    PCDB_SESSION_DATA  session_data;

    session_data.session_type = PCDB_SESSION_TYPE_SEARCH;

    status = PCDB_CreateSessionEx(client_handle,session_data, pSession_handle);

    return status;	
}
/*===========================================================================*/
XSTATUS PCDB_CreateSessionEx ( _in_ const PCDB_CLIENT_HANDLE client_handle,
                               _in_  PCDB_SESSION_DATA  session_data, 
                               _out_ PCDB_SESSION_HANDLE *pSession_handle )
{
    XDEBUG_DEFINE_FUNC(PCDB_CreateSessionEx)

    XSTATUS		status = XSTATUS_ERROR;

    XERR_CHECK_RAISE((XTRUE == bIs_PCDB_DB_Ready),
                                status, XSTATUS_BUSY);    
	
	XERR_CHECK_RAISE((XTRUE == PCDB_CLIENT_IsFreeSsnForClient(client_handle, session_data.session_type)),
                                status, XSTATUS_CLIENT_SESSIONS_FULL);    

    status = PCDB_CLIENT_AllocSsn(client_handle,session_data,pSession_handle);
    XERR_GO(status == XSTATUS_OK);

    XDEBUG_EXIT_POINT;
    if(status != XSTATUS_OK) {
        XDEBUG_LOW_REPORT_2(0u,"CreateSession: <Client Hndl:0x%x> failed<Status:%u>",client_handle,status);    
    }
    else {
        XDEBUG_LOW_REPORT_2(0u,"CreateSession: <Client Hndl:0x%x> <Ssn Hndl:0x%x>",client_handle,*pSession_handle);
    }
    return status;	
}


/*===========================================================================*/
XSTATUS PCDB_ValidateParam(PCDB_SEARCH_PARAM*  p_searchParam)
{
	XDEBUG_DEFINE_FUNC(PCDB_ValidateParam)

	XSTATUS 	status = XSTATUS_ERROR;
    XDEBUG_APIENTER_0(0u, "ENTRY");
    
    status = XSTATUS_OK;
    status = PCDB_Utils_ValidateParamBag(p_searchParam);

    XDEBUG_APIEXIT_1(0u, "return status %u", status);

    return status;	
}

/*===========================================================================*/
XSTATUS PCDB_StartSearch ( _in_ const PCDB_SESSION_HANDLE session_handle,
                           _in_ PCDB_SEARCH_PARAM*        pSearch_param,
                           _in_ PCDB_CLIENT_USER_DATA     user_data )
{
	XDEBUG_DEFINE_FUNC(PCDB_StartSearch)

	XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*   		pSearchSsn = NULL;
    XMSG                        msg;
	XSTATUS						lockStatus = XSTATUS_ERROR;	
	
    XDEBUG_APIENTER_1(0u, "Session Handle %lu",session_handle);
	status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
	XERR_GO(status == XSTATUS_OK);

	lockStatus = PCDB_Lock(pSearchSsn->hSsnSemHndl);
	XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
                                        status, XSTATUS_INVALID_HANDLE);
	XERR_CHECK_RAISE((!PCDB_IS_SEARCH_SSN_FREE(pSearchSsn)), 
                            status, XSTATUS_SEARCH_SESSION_IN_USE);

    XERR_CHECK_RAISE((PCDB_SESSION_TYPE_SEARCH == pSearchSsn->sessionData.session_type), 
                                        status, XSTATUS_INVALID_PARAMS);
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    if(XTRUE == pSearch_param->is_OfflineCacheEn)   {
        XDEBUG_LOW_REPORT_2(0u,"CreateSession OfflineCacheSSn:%u/%u",
            offline_Cache_ssn_count,PCDB_NumOfflineCacheSessions);
            
        XERR_CHECK_RAISE(((offline_Cache_ssn_count + 1) <= PCDB_NumOfflineCacheSessions),
                         status, X_ERROR);
        pSearchSsn->session_flags |= PCDB_SESSION_FLAG_OFFLINE_CACHED;
        offline_Cache_ssn_count++;
    }
#endif
    pSearchSsn->pcdbStartClientData = user_data;
    status = PCDB_Utils_CopyParam(&pSearchSsn->pSearchParam, pSearch_param);
    if(XSTATUS_OK != status) {
        XDEBUG_LOW_REPORT_1(0u,"PCDB_StartSearch copy params failed for SSN handle:0x%x",session_handle);
    }

    XERR_GO(X_OK == status);

    pSearchSsn->pcdbResultEncoding = pSearch_param->resultEncoding;
    pSearchSsn->pcdbResultLang     = pSearch_param->resultLang;

    status = PCDB_ResultList_Create(&(pSearchSsn->pstSearchResultList.pResultList));
    XERR_GO(X_OK == status);
    
	pSearchSsn->eUsageStatus = PCDB_SESSION_STATUS_START;

	/*Send PCDB_EVENT_START_SEARCH with session handle*/
	memset(&msg, 0, sizeof(XMSG));
	msg.type = PCDB_EVENT_START_SEARCH_SESSION;
	msg.info.l[0] = PCDB_GET_SESSION_INDEX(session_handle);
	msg.msg_class = XTVSER_MSG_CLASS;
	
	XERR_CHECK_RAISE((PCDB_SendMessage(&msg) == X_OK), status, XSTATUS_ERROR);

    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
     	PCDB_Unlock(pSearchSsn->hSsnSemHndl);
    }
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
	
}


/*===========================================================================*/


XSTATUS PCDB_GetResultsAsync(_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ PCDB_CLIENT_USER_DATA user_data)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetResultsAsync)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*   		pSearchSsn = NULL;
    XMSG                        msg;
    XSTATUS						lockStatus = XSTATUS_ERROR;	

    XDEBUG_APIENTER_1(0u, "Session Handle %lu",session_handle);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    lockStatus = PCDB_Lock(pSearchSsn->hSsnSemHndl);
    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
                                        status, XSTATUS_INVALID_HANDLE);

    XERR_CHECK_RAISE((!PCDB_IS_SEARCH_SSN_FREE(pSearchSsn)), 
						status, XSTATUS_SEARCH_SESSION_IN_USE);
    pSearchSsn->pcdbRetrieveAsyncData = user_data;


    memset(&msg, 0, sizeof(XMSG));
    msg.type = PCDB_EVENT_GET_RESULTS_ASYNC;
    msg.info.l[0] = PCDB_GET_SESSION_INDEX(session_handle);
    msg.msg_class = XTVSER_MSG_CLASS;

    XERR_CHECK_RAISE((PCDB_SendMessage(&msg) == X_OK), status, XSTATUS_ERROR);

    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(pSearchSsn->hSsnSemHndl);
    }
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	

}

/*========================================================================*/


XSTATUS PCDB_StopSearch ( _in_ const PCDB_SESSION_HANDLE session_handle,
								_in_ PCDB_CLIENT_USER_DATA user_data )
{
	XDEBUG_DEFINE_FUNC(PCDB_StopSearch)

	
	XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*   		pSearchSsn = NULL;
    XMSG                        msg;
	XSTATUS						lockStatus = XSTATUS_ERROR;	
		
    XDEBUG_APIENTER_1(0u, "Session Handle %lu",session_handle);

	status = PCDB_CLIENT_GetSearchSession(session_handle, &pSearchSsn);
			
	XERR_GO(status == XSTATUS_OK);

	lockStatus = PCDB_Lock(pSearchSsn->hSsnSemHndl);
	XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
	 											status, XSTATUS_INVALID_HANDLE);
	XERR_CHECK_RAISE((PCDB_SESSION_TYPE_SEARCH == pSearchSsn->sessionData.session_type), 
                                        status, XSTATUS_INVALID_PARAMS);
	pSearchSsn->pcdbStopClientData = user_data;
	XERR_CHECK_RAISE((pSearchSsn->eUsageStatus != PCDB_SESSION_STATUS_CLOSED),
										status, XSTATUS_ERROR);

	/*Send PCDB_EVENT_STOP_SEARCH_SESSION with session handle*/
	memset(&msg, 0, sizeof(XMSG));
	msg.type = PCDB_EVENT_STOP_SEARCH_SESSION;
	msg.info.l[0] = PCDB_GET_SESSION_INDEX(session_handle);
	msg.msg_class = XTVSER_MSG_CLASS;
	
	XERR_CHECK_RAISE((PCDB_SendMessage(&msg) == X_OK), status,XSTATUS_ERROR);

    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
    	PCDB_Unlock(pSearchSsn->hSsnSemHndl);
    }
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}

/*===========================================================================*/


XSTATUS PCDB_CloseSearch ( _in_ const PCDB_SESSION_HANDLE session_handle )
{
	XDEBUG_DEFINE_FUNC(PCDB_CloseSearch)

	XSTATUS  status = XSTATUS_ERROR;
    
    XDEBUG_APIENTER_1(0u, "Session Handle %lu",session_handle);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    PCDB_DropTranscodeMapTabl(session_handle);
#endif

	XERR_CHECK_RAISE((XSTATUS_OK == PCDB_CLIENT_FreeSearchSsnParams(session_handle, XFALSE)),
	                  status,
                      XSTATUS_ERROR);
	status = XSTATUS_OK;
    
    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}

/*===========================================================================*/

XSTATUS PCDB_ReleaseSession ( _in_ PCDB_SESSION_HANDLE sessionHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_ReleaseSession)
        
    XSTATUS      status = XSTATUS_OK;

    XERR_CHECK_RAISE((XSTATUS_OK == 
	                  PCDB_CLIENT_FreeSearchSsnParams(sessionHandle, XTRUE)),
	                  status,
                      XSTATUS_ERROR);

    XDEBUG_EXIT_POINT;
    if(status != XSTATUS_OK) {
        XDEBUG_LOW_REPORT_2(0u,"<Ssn Hndl:0x%x> failed <Status:%u>",sessionHandle,status);    
    }
    else {
        XDEBUG_LOW_REPORT_1(0u,"<Ssn Hndl:0x%x> SUCCESS",sessionHandle);
    }

    return status;	
}

/*===========================================================================*/

XSTATUS PCDB_GetResultProgramIds ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                   _in_ XULONG             retrivel_index,
								   _in_out_ XULONG*        pNum_elems,
                                   _in_out_ XPROGRAM_ID*   pProgram_ids,
                                   _in_ PCDB_CALLBACK_TYPE eCallBk_type)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetResultProgramIds)

    XSTATUS 						status = XSTATUS_ERROR;
    XSTATUS							lockStatus = XSTATUS_ERROR;	
    XULONG                          result_count = 0;
    PCDB_SEARCH_SESSION*            pSearchSsn = NULL;
    XULONG                          tmp_num_Elems = *pNum_elems;
	XULONG							tempOffset = 0;

    XDEBUG_APIENTER_1(0u, "Session Handle %lu",session_handle);
    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

#ifdef XTVSER_FEATURE_XTAG
    /* This API should not be called in case of tag autocomplete session */
    XERR_CHECK_RAISE((0 == (pSearchSsn->session_flags & PCDB_SESSION_FLAG_IS_TAG_AUTOCOMPLETE)),status, XSTATUS_ERROR);
#endif

    if(eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX)
    {
        lockStatus = PCDB_Lock(pSearchSsn->hSsnSemHndl);
    }
    
    if(pSearchSsn->pShortInfo != NULL)
    {
    /*clear relevnacy score if it is not freed*/
        PCDB_Free(pSearchSsn->pShortInfo);
        pSearchSsn->pShortInfo = NULL;
        pSearchSsn->numElementsRetrieved = 0;
    }

    PCDB_ResultList_Count(pSearchSsn->pstSearchResultList.pResultList, &result_count);   
	/*CIRCULAR NAVIGATION Changes*/
	XERR_CHECK_RAISE((retrivel_index < result_count), status, XSTATUS_INVALID_PARAMS);
	if(0 != (pSearchSsn->session_flags & PCDB_SESSION_FLAG_IS_CIRC_NAV_ENABLED)){
		if(*pNum_elems > result_count){
			/*If client asks for results more than actual count, change the num to max res count*/
			*pNum_elems = result_count;
			tmp_num_Elems = result_count;
		}
		if(*pNum_elems > (result_count-retrivel_index)){	
			/*Store tempOffset = the num of elem to be retrieved from index 0, 
				after fetching (result_count-retrivel_index) results.*/
			tempOffset = (result_count-retrivel_index);
			*pNum_elems = tempOffset;
		}
	}
	else{
        *pNum_elems = MIN(*pNum_elems, result_count);
	}
    XERR_CHECK_RAISE((pNum_elems != NULL), status, XSTATUS_INVALID_PARAMS);
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    if((pSearchSsn->pSearchParam->is_RelSoreCalcEn) ||
       (0 != (pSearchSsn->session_flags & PCDB_SESSION_FLAG_DO_GROUP)) ||
	   (0 != (pSearchSsn->session_flags & PCDB_SESSION_FLAG_OFFLINE_CACHED)))
#else
	   if((pSearchSsn->pSearchParam->is_RelSoreCalcEn) ||
       (0 != (pSearchSsn->session_flags & PCDB_SESSION_FLAG_DO_GROUP)))
#endif
    {
        /*allocate memory to store relevancy score for results in session*/
        pSearchSsn->pShortInfo = (PCDB_RESULT_SHORT_INFO*) PCDB_Malloc(
                                     (tmp_num_Elems)*sizeof(PCDB_RESULT_SHORT_INFO));
        XERR_CHECK_RAISE((pSearchSsn->pShortInfo != NULL), 
                                            status, XSTATUS_PCDB_OUT_OF_MEMORY);
    }

    if(pSearchSsn->collapseRelScore != PCDB_INVALID_RELEVANCY_SCORE)
    {
       pSearchSsn->collapseRelScore = PCDB_INVALID_RELEVANCY_SCORE;
    }

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    											status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->pstSearchResultList.pResultList != NULL),
    								status, XSTATUS_PCDB_OUT_OF_MEMORY);

    status = PCDB_CLIENT_GetProgramIdsFromResultList(session_handle, 
                                                     pSearchSsn->pstSearchResultList.pResultList,
                                                     retrivel_index,
                                                     pNum_elems,
                                                     pProgram_ids,0);
    if(XSTATUS_OK == status) {
        pSearchSsn->numElementsRetrieved = *pNum_elems;
    }

    /*CIRCULAR NAVIGATION CHANGES*/
    if(0 != (pSearchSsn->session_flags & PCDB_SESSION_FLAG_IS_CIRC_NAV_ENABLED)){
        if(tmp_num_Elems> (result_count-retrivel_index))
        {
            pProgram_ids += tempOffset;
            *pNum_elems = (tmp_num_Elems - tempOffset);
            /*reset ret index here*/
            retrivel_index = 0;
            status = PCDB_CLIENT_GetProgramIdsFromResultList(session_handle, 
                                        pSearchSsn->pstSearchResultList.pResultList,
                                        retrivel_index,
                                        pNum_elems,
                                        pProgram_ids,
                                        pSearchSsn->numElementsRetrieved);
            *pNum_elems = tmp_num_Elems;
            pProgram_ids -= tempOffset;
            if(XSTATUS_OK == status) {
                pSearchSsn->numElementsRetrieved += *pNum_elems;
            }
        }
    }
    

    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(pSearchSsn->hSsnSemHndl);
    }
    if(XSTATUS_OK == status)    {
        XDEBUG_LOW_REPORT_4(0u," Session Handle:0x%x, Indx:%lu, NmRqstd:%lu NmRtnd:%lu",
                    session_handle, retrivel_index,tmp_num_Elems,*pNum_elems);
    }
    else   XDEBUG_LOW_REPORT_2(0u,"status:%u, Session Handle:0x%x",status,session_handle);
    
    return status;	
}

/*===========================================================================*/

XSTATUS PCDB_ExpandSearchResultsProgramIds (
                                            _in_ const PCDB_SESSION_HANDLE session_handle,
                                            _in_ XULONG  group_Id,
                                            _in_ XULONG  retrivel_index,
                                            _in_out_ XULONG* pNum_elems_rqd,
                                            _out_ XULONG* pNum_elems_available,
                                            _in_out_ XPROGRAM_ID* pProgram_ids)

{
	XDEBUG_DEFINE_FUNC(PCDB_ExpandSearchResultsProgramIds)

    XSTATUS 						status = XSTATUS_ERROR;

    XDEBUG_APIENTER_2(0u, "Session Handle %lu, Group Id = %lu",session_handle, group_Id);

    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}

/*===========================================================================*/
/* @name  : PCDB_StartRetriveResultForProgId  
 * @brief : For the program id get the all the fields and store it in the internal structure
            this internal structure memory will be freed 
                when stop retrieve result for program id is called
 */
XSTATUS PCDB_StartRetriveResultForProgId (
								_in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type)
{

    XDEBUG_DEFINE_FUNC(PCDB_StartRetriveResultForProgId)

    XSTATUS 				status = XSTATUS_ERROR;

    //XDEBUG_APIENTER_2(0u, "Session Handle %lu, Prog Id = %lu",session_handle, program_id);
	
	status = PCDB_StartRetriveResultForProgIdInternal(session_handle, program_id, eCallBk_type);

    //XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	

}

/*===========================================================================*/

XSTATUS PCDB_StopRetriveResultForProgId (
								_in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type)
{
	XDEBUG_DEFINE_FUNC(PCDB_StopRetriveResultForProgId)

	XSTATUS						status = XSTATUS_ERROR;

    //XDEBUG_APIENTER_2(0u, "Session Handle %lu, Prog Id = %lu",session_handle, program_id);

	status = PCDB_StopRetriveResultForProgIdInternal(session_handle, program_id, eCallBk_type);
	
    //XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}

/*===========================================================================*/

XSTATUS PCDB_GetPropData (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XDATA *pData)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropData)

    XSTATUS 					status = XSTATUS_ERROR;

    //XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

	status = PCDB_GetPropDataInternal(session_handle, program_id, prop_num, pData);

    
    //XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;
}


/*===========================================================================*/
XSTATUS PCDB_GetPropString (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _in_out_ PCDB_STRING_DATA *pStr)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropString)
    		
    XSTATUS 					status = XSTATUS_ERROR;

    //XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

	status = PCDB_GetPropStringInternal(session_handle, program_id, prop_num, pStr);

    //XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_GetPropLong (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XULONG *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropLong)

    XSTATUS 					status = XSTATUS_ERROR;
		
    //XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu Prop = %u",session_handle, program_id, prop_num);

	status = PCDB_GetPropLongInternal(session_handle, program_id, prop_num, pVal);

    //XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}


/*===========================================================================*/

PUBFUNC XSTATUS PCDB_GetPropShort (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XUSHORT *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropShort)

    XSTATUS 					status = XSTATUS_ERROR;

    //XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_GetPropShortInternal(session_handle, program_id, prop_num, pVal);

    //XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}


/*===========================================================================*/

PUBFUNC XSTATUS PCDB_GetPropChar (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XUCHAR *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropChar)

    XSTATUS 					status = XSTATUS_ERROR;

    //XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_GetPropCharInternal(session_handle, program_id, prop_num, pVal);
  
    //XDEBUG_APIEXIT_1(0u, "return status %u", status);;
    return status;	
}

/*===========================================================================*/

XSTATUS PCDB_GetPropBool (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XBOOL *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropBool)
    		
    XSTATUS status = XSTATUS_ERROR;

    //XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

	status = PCDB_GetPropBoolInternal(session_handle, program_id, prop_num, pVal);
    
    //XDEBUG_APIEXIT_1(0u, "return status %u", status);

	return status;
}
/*===========================================================================*/

XSTATUS PCDB_GetPropXI64 (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XI64 *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropXI64)
    		
    XSTATUS status = XSTATUS_ERROR;

   // XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

	status = PCDB_GetPropXI64Internal(session_handle, program_id, prop_num, pVal);
    
    //XDEBUG_APIEXIT_1(0u, "return status %u", status);

	return status;
}
/*===========================================================================*/
XSTATUS PCDB_GetResultCount(_in_  const PCDB_SESSION_HANDLE session_handle,
                            _in_  PCDB_RETRIEVE_COUNT retrieve_count,
                            _out_ XUSHORT* count)
{

    XDEBUG_DEFINE_FUNC(PCDB_GetResultCount)

    XSTATUS                 status = XSTATUS_ERROR;
    XUSHORT                 queryLen = 0;
    XULONG*	                preparedStatement = NULL;   
    XCHAR                   stmt_buffer[PCDB_DB_UPDATE_STMT_LEN];   
	XSTATUS 				lockStatus = XSTATUS_ERROR;     
    PCDB_SEARCH_SESSION* 	pSearchSsn = NULL;
    PCDB_SEM_HNDL           sem_hdl = NULL;
    XULONG                  *DbHndl = NULL;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 
    XCHAR                   searchSsnTableName[SEARCH_TABLE_NAME_SIZE] = {'\0'};
#endif
    XDEBUG_APIENTER_1(0u, "Session Handle %lu ",session_handle);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);    

    if(PCDB_SESSION_TYPE_UPDATE == pSearchSsn->sessionData.session_type)
    {
        sem_hdl = updateSemaphoreHandle;
        if(PCDB_RESULT_TYPE_PROGRAM_ID == retrieve_count.retrieve_data.update_data.result_type)
        {
			XDEBUG_LOW_REPORT_2(0u,"GetResultCount of Program_ids for sequence_number = %lu and notification_type = %lu",
								retrieve_count.retrieve_data.update_data.sequence_number,retrieve_count.retrieve_data.update_data.event_type);
			queryLen = sprintf((char*)stmt_buffer,"SELECT COUNT(DISTINCT %s) FROM %s WHERE (%s = %d) AND (%s = %d);",
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
									update_schema_table_name,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
									(int)retrieve_count.retrieve_data.update_data.sequence_number,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
									(int)retrieve_count.retrieve_data.update_data.event_type);
			}
        else if (PCDB_RESULT_TYPE_PROP_ID == retrieve_count.retrieve_data.update_data.result_type)
        {
            switch(retrieve_count.retrieve_data.update_data.event_type)
			{
                case PCDB_EVENT_TYPE_UPDATED:
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
                case PCDB_EVENT_TYPE_TRANSCODE_UPDATED:
#endif
                    XDEBUG_LOW_REPORT_3(0u,"GetResultCount of Properties for sequence_number = %lu and notification_type = %lu and Program_id = %lu",
                                        retrieve_count.retrieve_data.update_data.sequence_number,retrieve_count.retrieve_data.update_data.event_type,retrieve_count.retrieve_data.update_data.prog_id);
                    queryLen = sprintf((char*)stmt_buffer,"SELECT COUNT(DISTINCT %s) FROM %s WHERE (%s = %d) AND (%s = %d) AND (%s = %d);",
                                        PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER),
									update_schema_table_name,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
									(int)retrieve_count.retrieve_data.update_data.sequence_number,
                                        PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                    (int)retrieve_count.retrieve_data.update_data.prog_id,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
									(int)retrieve_count.retrieve_data.update_data.event_type);

                    break;
                default:
               status = XSTATUS_ERROR;
                    break;


            }            
        }
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
        else if(PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID == retrieve_count.retrieve_data.update_data.result_type)
        {
            if(PCDB_EVENT_TYPE_TRANSCODE_UPDATED == retrieve_count.retrieve_data.update_data.event_type)
			{
            /* Get the count of transcode program IDs for which the transcode property was updated*/
                XDEBUG_LOW_REPORT_4(0u,"GetResultCount of Transcode Program_ids for sequence_number = %lu , record program id = %lu , prop_num = %lu, and notification_type = %lu",
                                    retrieve_count.retrieve_data.update_data.sequence_number,retrieve_count.retrieve_data.update_data.prog_id,retrieve_count.retrieve_data.update_data.prop_id,retrieve_count.retrieve_data.update_data.event_type);
                queryLen = sprintf((char*)stmt_buffer,"SELECT COUNT(DISTINCT %s) FROM %s WHERE (%s = %d) AND (%s = %d) AND (%s = %d) AND (%s = %d);",
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                                    update_schema_table_name,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                    (XULONG)retrieve_count.retrieve_data.update_data.sequence_number,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                    retrieve_count.retrieve_data.update_data.prog_id,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                    (XULONG)retrieve_count.retrieve_data.update_data.event_type,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER),
                                    retrieve_count.retrieve_data.update_data.prop_id);
            }
            else
            {
            /* Get the  count of transcode program IDs which were added/deleted*/
    			XDEBUG_LOW_REPORT_3(0u,"GetResultCount of Transcode Program_ids for sequence_number = %lu , record program id = %lu and notification_type = %lu",
    								retrieve_count.retrieve_data.update_data.sequence_number,retrieve_count.retrieve_data.update_data.prog_id,retrieve_count.retrieve_data.update_data.event_type);
                queryLen = sprintf((char*)stmt_buffer,"SELECT COUNT(DISTINCT %s) FROM %s WHERE (%s = %d) AND (%s = %d) AND (%s = %d);",
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
									update_schema_table_name,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
									(XULONG)retrieve_count.retrieve_data.update_data.sequence_number,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
									retrieve_count.retrieve_data.update_data.prog_id,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
									(XULONG)retrieve_count.retrieve_data.update_data.event_type);
            }
        }
#endif
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Invalid Result Type Specified");
            XERR_GO(status == XSTATUS_OK);
        }

    }
    else if (PCDB_SESSION_TYPE_SEARCH == pSearchSsn->sessionData.session_type)
    {
        switch(retrieve_count.retrieve_data.search_data.search_type)
        {
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT        
        case PCDB_SEARCH_RETRIEVE_RESULT_TYPE_TRANSCODE:
            sem_hdl = dbSemaphoreHandle;
            XDEBUG_LOW_REPORT_1(0u,"PCDB_GetResultCount called to get count of transcode entries for program = %u",
                                    retrieve_count.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id);
			if(pSearchSsn->session_flags & PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE)                
			{
				/* Transcode Search Param was set , hence get the result from mapping table*/
				queryLen = sprintf((char*)searchSsnTableName,"map_tbl_%x",(unsigned int)(session_handle));
				queryLen = sprintf((char*)stmt_buffer,"SELECT COUNT(transId) from %s where recpId = %d;",
												searchSsnTableName,                                           
												(XULONG)retrieve_count.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id);
			}
			else
			{
				/* Transcode Search Param was set , hence get the result from transcode table*/
				queryLen = sprintf((char*)stmt_buffer,"SELECT COUNT(tpId) from %s where srcpId = %d;",
												transcode_table_name,                                           
												(XULONG)retrieve_count.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id);
				}
            break;        
#endif
#ifdef XTVSER_FEATURE_XTAG
        case PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG:
            sem_hdl = pSearchSsn->hSsnSemHndl;
            break;
#endif
        default:
            XDEBUG_LOW_REPORT_0(0u,"Invaild type specified ");
            break;
			}
        }
        else
        {
        XDEBUG_LOW_REPORT_0(0u,"Invalid Session Type Received");
        }

    XERR_CHECK_RAISE((sem_hdl != NULL),status,XSTATUS_ERROR);

    lockStatus = PCDB_Lock(sem_hdl);
    if(0 == (pSearchSsn->session_flags & PCDB_SESSION_FLAG_IS_TAG_AUTOCOMPLETE))    
    {
    if(PCDB_SESSION_TYPE_UPDATE == pSearchSsn->sessionData.session_type)    
    {
            status = PCDB_GetDBHandle(PCDB_DB_TYPE_UPDATE, &DbHndl);
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
            status = PCDB_PrepareUpdateDBStmt(DbHndl, stmt_buffer, 
                            queryLen, &preparedStatement, (void*) 0);
    }
    else if(PCDB_SESSION_TYPE_SEARCH == pSearchSsn->sessionData.session_type)
    {
            status = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &DbHndl);
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);

            status = PCDB_PrepareDBStmt(DbHndl, stmt_buffer, 
                            queryLen, &preparedStatement, (void*) 0);    
    }
    status = PCDB_Utils_GetResultCount(pSearchSsn->sessionData.session_type,preparedStatement,count);
    }
#ifdef XTVSER_FEATURE_XTAG    
    else if(PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG == retrieve_count.retrieve_data.search_data.search_type)
    {
        /* This is tagging autocomplete session*/
        status = PCDB_ResultList_Count(pSearchSsn->pstSearchResultList.pResultList,(XULONG*)count);
        if(status != XSTATUS_OK)
        {
            XDEBUG_LOW_REPORT_0(0u, "PCDB_Search: result count retrieval failed");              
            *count = 0;
        }

    }
#endif
    XDEBUG_EXIT_POINT;
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(sem_hdl);
    }    

    XDEBUG_APIEXIT_1(0u, "return status %u", status);

	return status;    
}

XSTATUS PCDB_GetResultList (_in_ const PCDB_SESSION_HANDLE session_handle,
                                   _in_ PCDB_RETRIEVE_RESULT retrieve_result,
                                   _out_ PCDB_RESULT_SYSTEM_DLIST*  pObject_ids)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetResultList)

    XSTATUS             status      = XSTATUS_ERROR;
    XUSHORT             queryLen    = 0; 
    XULONG*	            preparedStatement = NULL;   
    XCHAR               stmt_buffer[PCDB_DB_UPDATE_STMT_LEN]; 
	XSTATUS 					lockStatus = XSTATUS_ERROR;     
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL; 
    PCDB_SEM_HNDL               sem_hdl = NULL;    
    XULONG                      *DbHndl = NULL;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 
    XCHAR                   searchSsnTableName[SEARCH_TABLE_NAME_SIZE] = {'\0'};
#endif    
#ifdef  XTVSER_FEATURE_XTAG
    PCDB_SEARCH_RESULT_LIST*        list;
   	PCDB_RESULT_SYSTEM_DLIST_NODE	node = NULL;   
   	PCDB_RESULT_LIST_DATA*		    resultListData = NULL;   
	PCDB_TAG_RESULT*                nodeData;
#endif
    XDEBUG_APIENTER_1(0u, "Session Handle %lu ",session_handle);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);    

#ifdef  XTVSER_FEATURE_XTAG
    list = &pSearchSsn->pstSearchResultList;
#endif
    status = PCDB_ResultList_Create(pObject_ids);    
    XERR_CHECK_RAISE((status == X_OK), status, XSTATUS_PCDB_OUT_OF_MEMORY);    

    if(PCDB_SESSION_TYPE_UPDATE == pSearchSsn->sessionData.session_type)
    {
        sem_hdl = updateSemaphoreHandle;
        if(PCDB_RESULT_TYPE_PROGRAM_ID == retrieve_result.retrieve_data.update_data.result_type)
        {
			XDEBUG_LOW_REPORT_2(0u,"GetResultList of Program_ids for sequence_number = %lu and notification_type = %lu",
								retrieve_result.retrieve_data.update_data.sequence_number,retrieve_result.retrieve_data.update_data.event_type);
			queryLen = sprintf((char*)stmt_buffer,"SELECT DISTINCT %s FROM %s WHERE (%s = %d) AND (%s = %d);",
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
									update_schema_table_name,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
									(int)retrieve_result.retrieve_data.update_data.sequence_number,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
									(int)retrieve_result.retrieve_data.update_data.event_type);
			}
        else if (PCDB_RESULT_TYPE_PROP_ID == retrieve_result.retrieve_data.update_data.result_type)
			{
			XDEBUG_LOW_REPORT_3(0u,"GetResultList of Properties for sequence_number = %lu and notification_type = %lu and Program_id = %lu",
								retrieve_result.retrieve_data.update_data.sequence_number,retrieve_result.retrieve_data.update_data.event_type,retrieve_result.retrieve_data.update_data.prog_id);
            queryLen = sprintf((char*)stmt_buffer,"SELECT DISTINCT %s FROM %s WHERE (%s = %d) AND (%s = %d) AND (%s = %d);",
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER),
									update_schema_table_name,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
									(int)retrieve_result.retrieve_data.update_data.sequence_number,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                    (int)retrieve_result.retrieve_data.update_data.prog_id,
									PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
									(int)retrieve_result.retrieve_data.update_data.event_type);
			}
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
        else if(PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID == retrieve_result.retrieve_data.update_data.result_type)
            {
            if(PCDB_EVENT_TYPE_TRANSCODE_UPDATED == retrieve_result.retrieve_data.update_data.event_type)
                {
            /* Get the transcode program IDs for which the transcode property was updated*/
                XDEBUG_LOW_REPORT_4(0u,"GetResultList of Transcode Program_ids for sequence_number = %lu , record program id = %lu , prop_num = %lu, and notification_type = %lu",
                                    retrieve_result.retrieve_data.update_data.sequence_number,retrieve_result.retrieve_data.update_data.prog_id,retrieve_result.retrieve_data.update_data.prop_id,retrieve_result.retrieve_data.update_data.event_type);
                queryLen = sprintf((char*)stmt_buffer,"SELECT DISTINCT %s FROM %s WHERE (%s = %d) AND (%s = %d) AND (%s = %d) AND (%s = %d);",
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                                    update_schema_table_name,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                    (XULONG)retrieve_result.retrieve_data.update_data.sequence_number,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                    retrieve_result.retrieve_data.update_data.prog_id,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                    (XULONG)retrieve_result.retrieve_data.update_data.event_type,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER),
                                    retrieve_result.retrieve_data.update_data.prop_id);
                }
                else
                {
            /* Get the transcode program IDs which were added/deleted*/
    			XDEBUG_LOW_REPORT_3(0u,"GetResultList of Transcode Program_ids for sequence_number = %lu , record program id = %lu and notification_type = %lu",
    								retrieve_result.retrieve_data.update_data.sequence_number,retrieve_result.retrieve_data.update_data.prog_id,retrieve_result.retrieve_data.update_data.event_type);
                queryLen = sprintf((char*)stmt_buffer,"SELECT DISTINCT %s FROM %s WHERE (%s = %d) AND (%s = %d) AND (%s = %d);",
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                                update_schema_table_name,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                (XULONG)retrieve_result.retrieve_data.update_data.sequence_number,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                retrieve_result.retrieve_data.update_data.prog_id,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                (XULONG)retrieve_result.retrieve_data.update_data.event_type);
            }
        }
#endif        
        else
            {
            XDEBUG_LOW_REPORT_0(0u,"Invalid Result Type Specified");
            XERR_GO(status == XSTATUS_OK);
        }

    }
    else if (PCDB_SESSION_TYPE_SEARCH == pSearchSsn->sessionData.session_type)
    {
        switch(retrieve_result.retrieve_data.search_data.search_type)
        {
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            case PCDB_SEARCH_RETRIEVE_RESULT_TYPE_TRANSCODE:
                sem_hdl = dbSemaphoreHandle;
                XDEBUG_LOW_REPORT_1(0u,"PCDB_GetResultList called to get transcode entries for program = %u",
                                    retrieve_result.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id);
    			if(pSearchSsn->session_flags & PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE)
	    		{
		    		/* Transcode Search Param was set , hence get the result from mapping table*/
			    	queryLen = sprintf((char*)searchSsnTableName,
			    	            "map_tbl_%x",(unsigned int)(session_handle));
				    queryLen = sprintf((char*)stmt_buffer,
                                "SELECT transId from %s where recpId = %d;",
								searchSsnTableName,
								(XULONG)retrieve_result.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id);
                }
                else
                {
    				/* Transcode Search Param was not set , hence get the result from transcode table*/
    				queryLen = sprintf((char*)stmt_buffer,
    				            "SELECT tpId from %s where srcpId = %d;",
								transcode_table_name,                                           
								(XULONG)retrieve_result.retrieve_data.search_data.search_retrieve_data.transcode_data.record_prog_id);
                }
                break;
#endif
#ifdef XTVSER_FEATURE_XTAG
                case PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG:
                    sem_hdl = pSearchSsn->hSsnSemHndl;
                    break;
#endif
                 default:
                    XDEBUG_LOW_REPORT_0(0u,"Invaild type specified ");
                    break;

            }            
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Invalid Session Type Received");
        }

    
    XERR_CHECK_RAISE((sem_hdl != NULL),status,XSTATUS_ERROR);

    lockStatus = PCDB_Lock(sem_hdl);
#ifdef XTVSER_FEATURE_XTAG    
    if(0 == (pSearchSsn->session_flags & PCDB_SESSION_FLAG_IS_TAG_AUTOCOMPLETE))    
    {
#endif    
        if(PCDB_SESSION_TYPE_UPDATE == pSearchSsn->sessionData.session_type)    
        {
            status = PCDB_GetDBHandle(PCDB_DB_TYPE_UPDATE, &DbHndl);
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
            status = PCDB_PrepareUpdateDBStmt(DbHndl, stmt_buffer, 
                         queryLen, &preparedStatement, (void*) 0);
        }
        else if(PCDB_SESSION_TYPE_SEARCH == pSearchSsn->sessionData.session_type)
        {
            status = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &DbHndl);
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
            status = PCDB_PrepareDBStmt(DbHndl, stmt_buffer, 
                         queryLen, &preparedStatement, (void*) 0);
        }
        if((XSTATUS_OK == status ) && (NULL != preparedStatement))
    	{
    		if(PCDB_SESSION_TYPE_UPDATE == pSearchSsn->sessionData.session_type)
    		{
    			status  = PCDB_Utils_GetResultList(pSearchSsn->sessionData.session_type,
    								retrieve_result.retrieve_data.update_data.result_type, 
    								preparedStatement, pObject_ids);
                PCDB_UpdateDB_Finalize(preparedStatement);                
    		}
    		else if(PCDB_SESSION_TYPE_SEARCH == pSearchSsn->sessionData.session_type)
    		{
    			/* Since it is a search session , as of now we fetch only transcode program IDs for a particular record program ID */
    			status  = PCDB_Utils_GetResultList(pSearchSsn->sessionData.session_type,
    								PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID, 
    								preparedStatement, pObject_ids);
                PCDB_DB_Finalize(preparedStatement);
            }
            preparedStatement = NULL;
        }
#ifdef XTVSER_FEATURE_XTAG            
    }
    else if(PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG == retrieve_result.retrieve_data.search_data.search_type)
    {
        /* This is tagging autocomplete session*/
        if(NULL != list->pResultList)
        {
            node = PCDB_ResultList_FirstNode(list->pResultList);
            while(NULL != node)
            {
             /* Read the tag handle from the internal list and populate it in the result list*/
                nodeData = (PCDB_TAG_RESULT*) PCDB_ResultList_NodeGet(node);    
                resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_Malloc(sizeof(PCDB_RESULT_LIST_DATA));
                resultListData->list_data.tag_handle = nodeData->tag_handle;
                status = PCDB_ResultList_AppendNode(resultListData, *pObject_ids);
                XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_LIST_FULL);
                if(node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)list->pResultList)) 
                   break;
                else    
                    node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)list->pResultList, node);                            
            }
        }
    }
#endif    
    XDEBUG_EXIT_POINT;

    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(sem_hdl);
    }   
    if(status != XSTATUS_OK) {
        XDEBUG_APIEXIT_1(0u, "return status %u", status);
    }

    return status;    
 }


PUBFUNC XSTATUS PCDB_ResultList_Free(PCDB_RESULT_SYSTEM_DLIST resultList)
{
    XDEBUG_DEFINE_FUNC(PCDB_ResultList_Free)

	XSTATUS                     status = XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "ENTRY");
	status = PCDB_Utils_ResultList_Free(resultList);
	XDEBUG_APIEXIT_0(0u, "EXIT");
	
	return status;

}


