/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:Impexp monitor provides PDL download progress to 
  requested clients (Play dirvers etc.)

  ===========================================================================
	File name: import_monitor.c    Author: ashokj  Date: 28/12/09

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "impexp_common.h"
#include "impexp_monitor.h"
#include <string.h> 
#include "xporting.h"
#include "pvr.h"
#include "ctm_common.h"
/*******************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_IMPEXP_MONITOR_FILE_ID, "IMPEXP_MONITOR");
#define _FILE_NAME_ "IMPEXP_MONITOR"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
	/*monitor reqiest handle*/
	typedef struct _MONITOR_HANDLE{
		char filename[IMPEXP_MAX_FILE_PATH_LENGTH];
		X1061_MonitorNotification_cb callback;
	}MONITOR_HANDLE;

	/*Data structure for CTM request*/
	typedef struct _IMPEXP_MONITOR{
			CTM_LISTENER_HANDLE 	listener_handle;
			CTM_TRANSFER_HANDLE 	transfer_handle;
			XI64		File_byte_count;
	}IMPEXP_MONITOR;
	
	/*Monitors request data structure */
	typedef struct _IMPEXP_MONITOR_DATA{
		MONITOR_HANDLE monitor_handle;	
		XULONG	min_progress_duration_msecs;
		XULONG max_progress_duration_msecs;
		XULONG progress_byte_threshold;
		void* userdata;
		IMPEXP_MONITOR ctm_request;
		XBOOL is_Active;
	}IMPEXP_MONITOR_DATA;	

/*******************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static void *ImpexpMonitorSemaphore;
static IMPEXP_MONITOR_DATA monitordata[IMPEXP_MONITOR_MAX];

/*****************************************************************************/

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/
PRVFUNC void ImpexpMonitorResetMonitorData(_in_ XUSHORT num);
PRVFUNC XUSHORT ImpexpMonitorFindFreeEntry(void);
PRVFUNC CTM_LISTENER_HANDLE ImpexpMonitorGetListenerHandle(_in_ XUSHORT index);
PRVFUNC void ImpexpMonitorSetListenerHandle(
				_in_ XUSHORT index,
				_in_ CTM_LISTENER_HANDLE listener_handle);
PRVFUNC void ImpexpMonitorSetTransferHandle(
				_in_ XUSHORT index,
				_in_ CTM_TRANSFER_HANDLE transfer_handle);
PRVFUNC void ImpexpMonitorSetFileSize(_in_ XUSHORT index,XI64 *File_byte_count);
PRVFUNC void ImpexpMonitorClearFileSize(_in_ XUSHORT index);
PRVFUNC XI64 ImpexpMonitorGetFileSize(_in_ XUSHORT index);
PRVFUNC XUSHORT ImpexpMonitorGetMonitorIndexFromHandle(_in_ MONITOR_HANDLE monitor_handle);
PRVFUNC XBOOL ImpexpMonitorIsConnected(_in_ XUSHORT index);
PRVFUNC XSTATUS ImpexpMonitorValidateMonitorID(_in_ XUSHORT index);
PRVFUNC void ImpexpMonitor_CTM_PROGRESS_NOTIFY(
				_in_ CTM_TRANSFER_HANDLE transfer_handle,
				_in_ CTM_LISTENER_PROGRESS_NOTIFY_EVENT event,
				_in_ CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle);
PRVFUNC XSTATUS ImpexpMonitorCTMConnect(_in_ XUSHORT index,_in_ CTM_SESSION_HANDLE session_handle);
PRVFUNC void ImpexpMonitorCTMDisconnect(_in_ XUSHORT index);
PRVFUNC XSTATUS ImpexpMonitorHandleMsgMonitorRegister(_in_ XMSG *msg) ;
PRVFUNC XSTATUS ImpexpMonitorHandleMsgMonitorUnRegister(_in_ XMSG *msg); 
PRVFUNC XSTATUS ImpexpMonitorHandleMsgDownLoadStarted(_in_ XMSG *msg);
PRVFUNC XSTATUS ImpexpMonitorHandleMsgDownLoadProgress(_in_ XMSG *msg); 
//PRVFUNC XSTATUS ImpexpMonitorHandleMsgDownLoadStopped(_in_ XMSG *msg) ;
PRVFUNC XSTATUS ImpexpMonitorUnLock(void);
PRVFUNC XSTATUS ImpexpMonitorLock(void);
/*--------------------------------------------------------------------------*/
PUBFUNC XSTATUS IMPEXPMONITOR_Init()
/*
Description:	Init of the IMPORT MONITOR module data.
				Initialize monitor data structure on boot.
Parameters:	
Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("IMPEXPMONITOR_Init");
	XSTATUS stat = X_OK;	
	int osStat = X_NDS_OS_STATUS_OK;
	XUSHORT num;	

	/* create impexp monitor semaphore*/
	osStat = X_NDS_OS_CreateSemaphore(&ImpexpMonitorSemaphore, 1); /* 1=not locked */

	if(osStat!=X_NDS_OS_STATUS_OK){
		stat=X_ERROR;	
	}

	/*set impexp monitor data to null on initialization*/
	memset(monitordata,0,sizeof(IMPEXP_MONITOR_DATA)*IMPEXP_MONITOR_MAX);		
		
	for( num = 0; num < IMPEXP_MONITOR_MAX; num++ ){		
		ImpexpMonitorResetMonitorData(num);
	}
	
	XDEBUG_TRACE1_1("End. stat:0x%x",stat);	
	return stat;
}

PRVFUNC void ImpexpMonitorResetMonitorData(_in_ XUSHORT num)
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorResetMonitorData");

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;

	lockStat = ImpexpMonitorLock();
	XERR_OK_AB_PRINT(lockStat);

	memset(monitordata[num].monitor_handle.filename,0,sizeof(IMPEXP_MAX_FILE_PATH_LENGTH));
	monitordata[num].monitor_handle.callback = IMPEXP_MONITOR_REGISTRATION_CALLBACK_ILLEGAL;		
	monitordata[num].max_progress_duration_msecs = XDURATION_NULL;
	monitordata[num].min_progress_duration_msecs = XDURATION_NULL;
	monitordata[num].progress_byte_threshold = IMPEXP_MONITOR_ILLEGAL_BYTE_THRESHOLD;		
	monitordata[num].userdata = XNULL;		
	monitordata[num].ctm_request.transfer_handle = CTM_TRANSFER_HANDLE_ILLEGAL;
	monitordata[num].ctm_request.listener_handle = CTM_LISTENER_HANDLE_ILLEGAL;		
	ImpexpMonitorClearFileSize(num);	
   	monitordata[num].is_Active = XFALSE;

	XDEBUG_EXIT_POINT;	
		
	if (lockStat == X_OK) {		
		lockStat = ImpexpMonitorUnLock();				
		if (stat == X_OK) {
			stat = lockStat;
		}
	}	

	XDEBUG_TRACE1_1("End. stat:0x%x",stat);	
}

PRVFUNC XUSHORT ImpexpMonitorFindFreeEntry()
/*!<
Description:Find free impexp monitor index to register new monitor register request.
Parameters:	
Returns:	free entry index.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorFindFreeEntry");
	int length;
	XUSHORT i;
	XUSHORT ret = IMPEXP_MONITOR_ILLEGAL_ENTRY;
	
	for (i=0; i<IMPEXP_MONITOR_MAX; i++) {
		
		length=strlen(monitordata[i].monitor_handle.filename);
		
		if ((monitordata[i].monitor_handle.callback == XNULL)&&(length == 0)){
				ret = i;
			break;
		}
    }
	XDEBUG_TRACE1_1("free monitor index:%d\n", ret);	
	return ret;
}


PRVFUNC CTM_LISTENER_HANDLE ImpexpMonitorGetListenerHandle(_in_ XUSHORT index) 
/*
Description:Get the value of CTM listner handle for respective impexp monitor index.
Parameters:	monitor index		
Returns:	CTM listner handle.
\*---------------------------------------------------------------------------*/
{
	return monitordata[index].ctm_request.listener_handle;
}

PRVFUNC XI64 ImpexpMonitorGetFileSize(_in_ XUSHORT index)
/*
Description:Get the updated filesize value from CTM for respective impexp monitor index.
Parameters:	monitor index		
Returns:	CTM listner handle.
\*---------------------------------------------------------------------------*/
{
	return monitordata[index].ctm_request.File_byte_count;
}

PRVFUNC void ImpexpMonitorSetListenerHandle(
				_in_ XUSHORT index,
				_in_ CTM_LISTENER_HANDLE listener_handle)
/*
Description: Set the value of CTM listner handle for respective impexp monitor index.
Parameters:	monitor index		
Returns:	CTM listner handle.
\*---------------------------------------------------------------------------*/
{
	monitordata[index].ctm_request.listener_handle = listener_handle;
return;
}

PRVFUNC void ImpexpMonitorSetTransferHandle(
				_in_ XUSHORT index,
				_in_ CTM_TRANSFER_HANDLE transfer_handle) 
/*
Description: Set the value of CTM transfer handle for respective monitor index.
Parameters:	monitor index		
Returns:	CTM listner handle.
\*---------------------------------------------------------------------------*/
{
	monitordata[index].ctm_request.transfer_handle = transfer_handle;
return;
}

PRVFUNC void ImpexpMonitorSetFileSize(
				_in_ XUSHORT index,
				_in_ XI64 *File_byte_count) 
/*
Description: Set the downloaded file size in bytes for respective monitor index.
Parameters:	monitor index		
Returns:
\*---------------------------------------------------------------------------*/
{	
   monitordata[index].ctm_request.File_byte_count = *File_byte_count; 
return;
}

PRVFUNC void ImpexpMonitorClearFileSize(_in_ XUSHORT index)
/*
Description: Reset the  file byte count to 0 for respective monitor index.
Parameters: monitor index		
Returns:	
\*---------------------------------------------------------------------------*/
{
	static XI64		File_byte_count;
	static XBOOL	zero_init = XFALSE;

	if (!zero_init) {    	
		XI64SetLong(&File_byte_count, 0, 0);
		zero_init = XTRUE;
	}
	ImpexpMonitorSetFileSize(index, &File_byte_count);
	return;
}

PRVFUNC XUSHORT ImpexpMonitorGetMonitorIndexFromHandle(_in_ MONITOR_HANDLE monitor_handle)
/*
Description: Get the monitor index value as per the given monitor handle.
Parameters: monitor handle		
Returns:	monitor entry index.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorGetMonitorIndexFromHandle");
	XUSHORT i;
	XUSHORT ret = IMPEXP_MONITOR_ILLEGAL_ENTRY;
	int compare;
	
		for(i=0;i<IMPEXP_MONITOR_MAX;i++){
			compare=XSTRING_stricmp (monitordata[i].monitor_handle.filename,monitor_handle.filename);
			if((monitordata[i].monitor_handle.callback==monitor_handle.callback)&&(compare==0))				
			{
				ret=i;
				break;
			}
		}
	XDEBUG_TRACE1_1("IndexFromHandle:%d\n", ret);	
	return ret;
}

PRVFUNC XBOOL ImpexpMonitorIsConnected(_in_ XUSHORT index) 
/*
Description: Check given index, Impexp monitor is connected with CTM or not.
Parameters:	monitor index		
Returns:	XTRUE/XFALSE
\*---------------------------------------------------------------------------*/
{
	/* XBOOL is enum - to prevent warning must return explict value of enum */
	return (ImpexpMonitorGetListenerHandle(index) != CTM_LISTENER_HANDLE_ILLEGAL) ?
					XTRUE : XFALSE;
}

PRVFUNC XSTATUS ImpexpMonitorValidateMonitorID(_in_ XUSHORT index)
/*
Description: check given monitor index is valid or not.
Parameters: monitor index		
Returns:	X_OK or IMPEXP_MONITOR_ERR_INVALID_HANDLE.
\*---------------------------------------------------------------------------*/
{
	
	XDEBUG_DEFINE_FUNC_INFO("ImpexpValidateMonitorID");
	
	XSTATUS stat = X_OK;

	if (index >= IMPEXP_MONITOR_ILLEGAL_ENTRY) {
		stat = IMPEXP_MONITOR_ERR_INVALID_HANDLE;
		XERR_OK_GO(stat);
	}
	
	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS X1061_MonitorRegister(
				_in_ X1061_MonitorNotification_cb monitor_notification_cb,
				_in_ const char *ksz_path_and_file_with_extension,
				_in_ unsigned long min_progress_duration_msecs,
				_in_ unsigned long max_progress_duration_msecs,
				_in_ unsigned long progress_byte_threshold,
				_in_ void * user_data
				) 			
/* @brief Register a callback to call for file monitoring 
 * @return XSTATUS The result of registering for monitoring.
 * @ Upon successfull registration E_X1061_MONITOR_REGISTERED_NFY will be send 
 * @param[in] monitor_notification_cb notification callback. 
 * @param[in] ksz_path_and_file_with_extension full NULL terminated string contained the path and file name. 
 * @param[in] min_progress_duration_msecs Min time in milliseconds between progress notifications,
 *				to avoid overloading system
 * @param[in] max_progress_duration_msecs Max duration in milliseconds between notifications,
 *				so that notifications are sent even when there is no progress
 * @param[in] progress_byte_threshold Default threshold to send progress notifications 
 	byte-threshold - must be > 0 (otherwise, monitoring is not started).
	min/max duration - can be 0 - to be ignored.
	min/max has a higher strength than the byte-threshold, meaning - 
	if according to the required-duration a notification should be sent/not-sent - 
	it will be sent/not-sent even if the number of bytes is lower/higher than the byte-threshold.
 * @param[in] user_data  Value to be passed back in the callback 
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("X1061_MonitorRegister");

		XSTATUS stat = X_OK;
		XSTATUS lockStat = X_ERROR;
		XUSHORT newEntry = IMPEXP_MONITOR_ILLEGAL_ENTRY;
		XMSG msg;				
		
		if((progress_byte_threshold ==IMPEXP_MONITOR_ILLEGAL_BYTE_THRESHOLD)||
			(ksz_path_and_file_with_extension == XNULL)||(monitor_notification_cb==XNULL))
		{
			XDEBUG_TRACE1_0("progress_byte_threshold is illegal or file poiner is NULL\n");
			stat=IMPEXP_MONITOR_ERR_INVALID_DATA;
			XERR_OK_GO(stat);		
		}
	
		XDEBUG_TRACE2_1("file path:%s\n", ksz_path_and_file_with_extension);
		XDEBUG_TRACE2_1("minduratuin:%ld\n", max_progress_duration_msecs);
		XDEBUG_TRACE2_1("maxduration:%ld\n", min_progress_duration_msecs);
		XDEBUG_TRACE2_1("bytethresold:%ld\n", progress_byte_threshold);
		XDEBUG_TRACE2_1("userdata:%d\n", (int*)user_data);

		lockStat = ImpexpMonitorLock();
		XERR_OK_AB_PRINT(lockStat);

			/*Maximum number of monitors already created */
		newEntry = ImpexpMonitorFindFreeEntry();
			
		if(newEntry == IMPEXP_MONITOR_ILLEGAL_ENTRY) {
			XDEBUG_TRACE1_0("IMPEXP_MONITOR_ERR_OUT_OF_HANDLES\n");
			stat = IMPEXP_MONITOR_ERR_OUT_OF_HANDLES;
			XERR_OK_GO(stat);
		} 		
		/*monitor handle*/
		strncpy(monitordata[newEntry].monitor_handle.filename,ksz_path_and_file_with_extension,IMPEXP_MAX_FILE_PATH_LENGTH);
		monitordata[newEntry].monitor_handle.callback=monitor_notification_cb;
		
		monitordata[newEntry].max_progress_duration_msecs=max_progress_duration_msecs;
		monitordata[newEntry].min_progress_duration_msecs=min_progress_duration_msecs;
		monitordata[newEntry].progress_byte_threshold=progress_byte_threshold;		
		monitordata[newEntry].userdata=user_data;
		/*ctm request data*/
		monitordata[newEntry].ctm_request.transfer_handle=CTM_TRANSFER_HANDLE_ILLEGAL;
		monitordata[newEntry].ctm_request.listener_handle=CTM_LISTENER_HANDLE_ILLEGAL;		
		ImpexpMonitorClearFileSize(newEntry);
		monitordata[newEntry].is_Active= XTRUE;

		msg.XCLASS = IMPEXP_MSG_CLASS;
		msg.XTYPE = E_IMPEXP_MSG_TYPE_MONITOR_REGISTER;
		msg.IMPEXP_MSG_MONITOR_INDEX =newEntry;		   
		stat = IMPEXP_SendMessage(&msg);		
		XERR_OK_GO(stat);

		XDEBUG_EXIT_POINT;	
		
		if (lockStat == X_OK) {
			lockStat = ImpexpMonitorUnLock();				
			if (stat == X_OK) {
				stat = lockStat;
			}
		}
	XDEBUG_TRACE1_1("End. stat:0x%x",stat);
	return stat;
}

PUBFUNC XSTATUS X1061_MonitorUnregister(_in_ X1061_MonitorNotification_cb monitor_notification_cb,
											_in_ const char *ksz_path_and_file_with_extension) 
/* @brief Cancel a registered callback  *
 * @param[in] monitor_notification_cb notification callback.  *
 * @param[in] ksz_path_and_file_with_extension full NULL terminated string contained the path and file name. 
 * @return XSTATUS The result of cancelling the registration.
 * @ Upon successfull unregistration E_X1061_MONITOR_UNREGISTERED_NFY will be send
 \*---------------------------------------------------------------------------*/
 {
	XDEBUG_DEFINE_FUNC_INFO("X1061_MonitorUnregister");
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	MONITOR_HANDLE monitor_handle;
	XUSHORT index;
	XMSG msg;

	lockStat = ImpexpMonitorLock();
	XERR_OK_AB_PRINT(lockStat);	

	if((ksz_path_and_file_with_extension == XNULL)||(monitor_notification_cb==XNULL))
	{
		XDEBUG_TRACE1_0("file poiner or function poiner is NULL\n");
		stat=IMPEXP_MONITOR_ERR_INVALID_DATA;
		XERR_OK_GO(stat);		
	}
	
	XDEBUG_TRACE2_1("file path:%s\n", ksz_path_and_file_with_extension);

	monitor_handle.callback=monitor_notification_cb;
	strncpy(monitor_handle.filename,ksz_path_and_file_with_extension,IMPEXP_MAX_FILE_PATH_LENGTH);

	index=ImpexpMonitorGetMonitorIndexFromHandle(monitor_handle);

	stat = ImpexpMonitorValidateMonitorID(index);
	XERR_OK_GO(stat);

	monitordata[index].is_Active= XFALSE;

	msg.XCLASS = IMPEXP_MSG_CLASS;
	msg.XTYPE = E_IMPEXP_MSG_TYPE_MONITOR_UNREGISTER;
	msg.IMPEXP_MSG_MONITOR_INDEX = index;	   
	stat = IMPEXP_SendMessage(&msg);
	XERR_OK_GO(stat);	

	XDEBUG_EXIT_POINT;		

	if (lockStat == X_OK) {
		lockStat = ImpexpMonitorUnLock();				
		if (stat == X_OK) {
			stat = lockStat;
		}
	}
	XDEBUG_TRACE1_1("End. stat:0x%x",stat);
return stat;
}

PRVFUNC void ImpexpMonitor_CTM_PROGRESS_NOTIFY(
				_in_ CTM_TRANSFER_HANDLE transfer_handle,
				_in_ CTM_LISTENER_PROGRESS_NOTIFY_EVENT event,
				_in_ CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle)
/*
Description: This is callback function registered by Impexp with CTM to get download progress 
			 [stopped / progress] events.
Parameters:
			[in ]	CTM_TRANSFER_HANDLE 		
				Handle to a content transfer (metadata or stream) 
			[in]	CTM_LISTENER_PROGRESS_NOTIFY_EVENT 
				Content transfer progress notification events.
				Progress notifications are sent according to requested time granularity
				Or requested bytes granularity of stream transferred.
			[in] 	CTM_LISTENER_NOTIFY_PARAMS_HANDLE
				Handle that identifies a notification parameter bag.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitor_CTM_PROGRESS_NOTIFY");
	XSTATUS		stat = X_OK;
	XSTATUS 	lockStat = X_ERROR;
	XULONG		user_data;
	XUSHORT		index;
	XI64		File_byte_count;  
  	XCHAR		file_byte[50];
	XMSG msg;

	XDEBUG_TRACE1_1 ("CTM Progress received:  event= %d",event);

	lockStat = ImpexpMonitorLock();
	XERR_OK_AB_PRINT(lockStat);

	if (stat == X_OK) {
		stat  = CTM_LISTENER_GetUserData(handle, &user_data);
		index = (XUSHORT) user_data;
		/*
		 * Safety check: user_data should reference an allocated impexp monitor.
		 */
		if (ImpexpMonitorValidateMonitorID(index)==X_OK) {
			switch (event) {		
			case E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT:				
				stat = CTM_LISTENER_GetFileByteCount(handle,&File_byte_count);
				XERR_OK_GO(stat);
					
          		sprintf(file_byte, "%s", XI64ToChar(&File_byte_count));

          		XDEBUG_TRACE1_2("Progress received: index=%d File bytes= %s\n",index,file_byte);
			
				ImpexpMonitorSetFileSize(index,&File_byte_count);
		
				msg.XCLASS = IMPEXP_MSG_CLASS;
				msg.XTYPE =E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_PROGRESS;
				msg.IMPEXP_MSG_MONITOR_INDEX = index;								
				stat = IMPEXP_SendMessage(&msg);
				XERR_OK_GO(stat);
				break;		

			case E_CTM_LISTENER_PROGRESS_NOTIFY_EV_STOPPED:
				XDEBUG_WARN1_1 ("stopped event is not expected as monitor=[%d] has already disconnected by IMPEXPMONITOR_DownloadStop\n",index);
				break;
					
			default:
				XDEBUG_ASSERT_ZERO("Unknown CTM progress listener event.");
				break;
			}
		} else {
      /* CTM may call the callback on an invalid monitor index.
         The detach process in the CTM is asynchronous,i.e., monitor request to detach, CTM receive 
         this request and send a message to himself. Between the time CTM send the internal message 
         and handles it another callback takes place regarding this monitor index.  
      */		
      	XDEBUG_WARN2_0 ("Invalid monitor index from CTM");      
		}		
	}
	
	XDEBUG_EXIT_POINT;	
	if (lockStat == X_OK) {
			lockStat = ImpexpMonitorUnLock();				
			if (stat == X_OK) {
				stat = lockStat;
			}
		}	
	XDEBUG_TRACE1_1("stat=%d",stat);	
	return;
}

PRVFUNC XSTATUS ImpexpMonitorCTMConnect(_in_ XUSHORT index,_in_ CTM_SESSION_HANDLE session_handle)
/*
Description: Register Impexp callback function with CTM to get 
			 download notification on content downloads start.
Parameters: [in] index, Array index value of active monitor
			[in] *session_handle , CTM Session handle to get CTM transfer handle.
Return values: XSTATUS [X_OK /X_ERROR]
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorCTMConnect");
	
	XSTATUS								stat			= X_OK;
	CTM_TRANSFER_HANDLE					transfer_handle = CTM_TRANSFER_HANDLE_ILLEGAL;
	CTM_LISTENER_REQUEST_PARAMS_HANDLE	params_handle   = CTM_LISTENER_REQUEST_PARAMS_HANDLE_ILLEGAL;
	CTM_LISTENER_HANDLE					listener_handle = CTM_LISTENER_HANDLE_ILLEGAL;
	XBOOL								isRequestParams = XFALSE; 
	int									count = 0;

	stat=(session_handle != CTM_SESSION_HANDLE_ILLEGAL)?(X_OK):(X_ERROR);
	XERR_OK_GO(stat);
	
	stat = ImpexpMonitorValidateMonitorID(index);
	XERR_OK_GO(stat);

	stat= CTM_SessionFindTransferByType(
						session_handle,
						E_CTM_CONTENT_TYPE_STREAM,
						&transfer_handle, 1, &count);
	XERR_OK_GO(stat);

	if (count > 1) {
		XDEBUG_ASSERT_ZERO("CTM fatal: multiple transfers unexpected");
	}

	stat=CTM_LISTENER_RequestParamsCreate(&params_handle);
	XERR_OK_GO(stat);
	
	isRequestParams = XTRUE;

  /* Set byte threshold */
    stat=CTM_LISTENER_RequestParamsSetByteThreshold(params_handle, monitordata[index].progress_byte_threshold) ;
	XERR_OK_GO(stat);

	/* Set max delay in progress (duration) */
	stat= CTM_LISTENER_RequestParamsSetMaxDuration(params_handle, monitordata[index].max_progress_duration_msecs);
	XERR_OK_GO(stat);

	/* Set min gap between progress notification (duration)  */
	stat = CTM_LISTENER_RequestParamsSetMinDuration(params_handle, monitordata[index].min_progress_duration_msecs);
	XERR_OK_GO(stat);

	/*set impexp monitor index*/
	stat = CTM_LISTENER_RequestParamsSetUserData(params_handle, index);
	XERR_OK_GO(stat);

	stat= CTM_LISTENER_AttachProgressListener(
					transfer_handle,
					ImpexpMonitor_CTM_PROGRESS_NOTIFY,
					params_handle,
					&listener_handle);
	XERR_OK_GO(stat);

	ImpexpMonitorSetListenerHandle(index, listener_handle);
	ImpexpMonitorSetTransferHandle(index, transfer_handle);
	ImpexpMonitorClearFileSize(index);

	XDEBUG_EXIT_POINT;
	#ifdef XDEBUG_FLD_COMPILE_LEVEL
		switch (stat) {
			case CTM_ERR_INVALID_HANDLE:
				XDEBUG_ASSERT_ZERO(
					"impexp monitor Fatal: Property value E_IMPEXP_CONT_STATE_IMPORTING, "
					"but IMPEXP gave CTM session handle that CTM claims is invalid.");
				break;
			case CTM_ERR_CANT_ALLOCATE:
				XDEBUG_ASSERT_ZERO(
					"impexp monitor Fatal: CTM cant allocate another listener.");
				break;
			default:
				break;
		}
	#endif

	if (isRequestParams) {
		stat=CTM_LISTENER_RequestParamsDestroy(params_handle);
	}
	return stat ;
}

PRVFUNC void ImpexpMonitorCTMDisconnect(_in_ XUSHORT index)
/*	
Description: Cancel the Impexp callback registration with CTM on download stopped or 
		 	 monitor unregister request from play driver.
Parameters: [in] index, Array index value of active monitor
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorCTMDisconnect");
	XSTATUS stat 		= X_OK;	
	
	CTM_LISTENER_HANDLE listener_handle = ImpexpMonitorGetListenerHandle(index);

	ImpexpMonitorSetListenerHandle(index, CTM_LISTENER_HANDLE_ILLEGAL);

	/* Ignore stat */
	stat=CTM_LISTENER_Detach(listener_handle);

	if(stat!= X_OK){		
		XDEBUG_WARN1_0("Error in progress listner detach from CTM\n");		
	}	
	return;
}

PRVFUNC XSTATUS ImpexpMonitorHandleMsgMonitorRegister(_in_ XMSG *msg) 
/*
Description: Handle monitor register request from play driver.
			 If play driver monitor registration request is succeeded then file size 
			 and E_X1061_MONITOR_REGISTERED_NFY notification to play driver is posted 
			 by this function. If content is already importing then post the start 
			 notification also E_X1061_MONITOR_IP_DOWNLOAD_STARTED_NFY
Parameters:  [in] msg , contains message type + monitor index
Return values: XSTATUS [X_OK /X_ERROR]
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorHandleMsgMonitorRegister");

	XSTATUS stat 		= X_OK;	
	XUSHORT index		= IMPEXP_MONITOR_ILLEGAL_ENTRY;			
	CTM_SESSION_HANDLE session_handle=CTM_SESSION_HANDLE_ILLEGAL;
	XI64 currentSize;
		
	index=(XUSHORT)msg->IMPEXP_MSG_MONITOR_INDEX;		
	XDEBUG_TRACE2_1("monitor index:%d\n", index);

	stat = ImpexpMonitorValidateMonitorID(index);
	XERR_OK_GO(stat);

	stat=IMPEXP_GetFileSizeBytes(monitordata[index].monitor_handle.filename,&currentSize);
	XERR_OK_GO(stat);				
		
	if (XTRUE == IMPEXP_IsRegisteredFileDownloading(monitordata[index].monitor_handle.filename, &session_handle))
	{
		/*register with CTM to get progress*/
		stat=ImpexpMonitorCTMConnect(index,session_handle);
				XERR_OK_GO(stat);

					/*send registered notification to client*/
		monitordata[index].monitor_handle.callback(monitordata[index].monitor_handle.filename,E_X1061_MONITOR_REGISTERED_NFY,&currentSize,monitordata[index].userdata);
		XDEBUG_TRACE2_0("PDL event registered notification sent\n");

					/*send started notification to client*/
		monitordata[index].monitor_handle.callback(monitordata[index].monitor_handle.filename,E_X1061_MONITOR_IP_DOWNLOAD_STARTED_NFY,&currentSize,monitordata[index].userdata);
		XDEBUG_TRACE2_0("PDL event started notification sent\n");
	}						
	else{	
			/*send registered notification to client*/
			monitordata[index].monitor_handle.callback(monitordata[index].monitor_handle.filename,E_X1061_MONITOR_REGISTERED_NFY,&currentSize,monitordata[index].userdata);
		XDEBUG_TRACE2_0("NON-PDL event registered notification sent\n");
	}		

	XDEBUG_EXIT_POINT;		

	if (stat !=X_OK)/*reset  monitor data if registration is not successfull*/	
		ImpexpMonitorResetMonitorData(index);	
		
	XDEBUG_TRACE1_1("End. stat:0x%x",stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpMonitorHandleMsgMonitorUnRegister(_in_ XMSG *msg) 
/*
Description: Handle monitor unregister request from play driver.
			 If play driver monitor unregistered requests succeeded then file size 
			 and E_X1061_MONITOR_UNREGISTERED_NFY notification to play driver is 
			 posted by this function. I f content download still going on then post 
			 stopped notification also E_X1061_MONITOR_IP_DOWNLOAD_STOPPED_NFY
Parameters:[in] msg , contain message type + monitor index
Return values:  XSTATUS [X_OK /X_ERROR]
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorHandleMsgMonitorUnRegister");

	XSTATUS stat 		= X_OK;						
	XUSHORT index=IMPEXP_MONITOR_ILLEGAL_ENTRY;
	XI64 currentSize;

	index = (XUSHORT)msg->IMPEXP_MSG_MONITOR_INDEX;			
	XDEBUG_TRACE2_1("monitor index:%d\n", index);
		
	stat = ImpexpMonitorValidateMonitorID(index);
	XERR_OK_GO(stat);
		
	stat=IMPEXP_GetFileSizeBytes(monitordata[index].monitor_handle.filename,&currentSize);
	XERR_OK_GO(stat);
		
	if(XTRUE == ImpexpMonitorIsConnected(index))
		ImpexpMonitorCTMDisconnect(index);		
		
	/* callback to playdriver with E_X1061_MONITOR_UNREGISTERED_NFY */
	monitordata[index].monitor_handle.callback(monitordata[index].monitor_handle.filename,E_X1061_MONITOR_UNREGISTERED_NFY,&currentSize,monitordata[index].userdata);

	/*reset  monitor data if unregister successfull*/
	ImpexpMonitorResetMonitorData(index);			

	XDEBUG_EXIT_POINT;		
	
	XDEBUG_TRACE1_1("End. stat:0x%x",stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpMonitorHandleMsgDownLoadStarted(_in_ XMSG *msg) 
/*
Description: Send download started notification to play driver.
	 		 Call driver registered callback with E_X1061_MONITOR_IP_DOWNLOAD_STARTED_NFY and file size.
Parameters: [in] msg , contains message type + monitor index/IMPEXP handle
Return values: XSTATUS [X_OK /X_ERROR]
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorHandleMsgDownLoadStarted");
		
	XSTATUS stat 	 = X_OK;			
	IMPEXP_HANDLE handle;			
	int length, isDiff;
	XUSHORT i;
	IMPEXP_CONT_INFO contInfo;	
	XPROGRAM_ID progid=XPROGRAM_ID_ILLEGAL;
	CTM_SESSION_HANDLE session_handle=CTM_SESSION_HANDLE_ILLEGAL;

	handle = (XULONG)msg->IMPEXP_MSG_HANDLE;		
	XDEBUG_TRACE2_1("handle:0x%x", handle);

	if (handle == IMPEXP_HANDLE_ILLEGAL){
		stat=IMPEXP_ERR_INVALID_HANDLE;
		XERR_OK_GO(stat);
	}

	stat= IMPEXP_CONT_GetDownloadInfo(handle,&contInfo);
	XERR_OK_GO(stat);						

	stat=IMPEXP_GetProgramID(handle,&progid);
	XERR_OK_GO(stat);

	stat=IMPEXP_GetProgressHandle(progid, &session_handle);
	XERR_OK_GO(stat);

	for(i=0;i<IMPEXP_MONITOR_MAX;i++)
	{
		/*handle only active registered request*/
		if(monitordata[i].is_Active == XTRUE)
		{
			length=strlen(monitordata[i].monitor_handle.filename);
			if((monitordata[i].monitor_handle.callback!=XNULL)&&(length != 0))
			{
				isDiff=XSTRING_stricmp(monitordata[i].monitor_handle.filename,contInfo.fullPath);				

				if(isDiff == 0)
				{
					/*if not connected with CTM, connect to get progress data */
					if(XFALSE == ImpexpMonitorIsConnected(i))
					{
						XDEBUG_TRACE1_2("monitor index=[%d] not connected with CTM session_handle=%ld\n",i,session_handle); 
						stat=ImpexpMonitorCTMConnect(i,session_handle);
						if(stat!=X_OK)
						{
							XDEBUG_TRACE1_1("Not able to connect wit CTM stat:0x%x\n",stat);
							continue;
						}
					}
					monitordata[i].monitor_handle.callback(monitordata[i].monitor_handle.filename,E_X1061_MONITOR_IP_DOWNLOAD_STARTED_NFY,&contInfo.appendPoint,monitordata[i].userdata);
				}
			}				
		}				
	}
	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS ImpexpMonitorHandleMsgDownLoadProgress(_in_ XMSG *msg) 
/*
Description: Send down load progress notification to play driver. 
			 Call driver registered callback with file size and E_X1061_MONITOR_IP_DOWNLOAD_PROGRESS_NFY
Parameters: [in] msg, contains message type + monitor index
Return values:  XSTATUS [X_OK /X_ERROR]
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorHandleMsgDownLoadProgress");
		
	XSTATUS stat=X_OK; 
	XUSHORT index=IMPEXP_MONITOR_ILLEGAL_ENTRY;
	XI64 currentSize;
	XCHAR	file_byte[50];
		
	index = (XUSHORT)msg->IMPEXP_MSG_MONITOR_INDEX;	
	XDEBUG_TRACE2_1("monitor index:%d\n", index);

	stat = ImpexpMonitorValidateMonitorID(index);
	XERR_OK_GO(stat);
	
    currentSize=ImpexpMonitorGetFileSize(index);
	sprintf(file_byte, "%s", XI64ToChar(&currentSize));
		
	XDEBUG_TRACE1_1("current byte count :%s\n", file_byte);
		
	if(monitordata[index].is_Active ==XTRUE)
	{	
		/*callback to play driver with E_X1061_MONITOR_IP_DOWNLOAD_PROGRESS_NFY*/
		monitordata[index].monitor_handle.callback(monitordata[index].monitor_handle.filename,E_X1061_MONITOR_IP_DOWNLOAD_PROGRESS_NFY,&currentSize,monitordata[index].userdata);
	}

	XDEBUG_EXIT_POINT;	
	XDEBUG_TRACE1_1("End. stat:0x%x",stat);
	return X_OK;
}

#if 0
PRVFUNC XSTATUS ImpexpMonitorHandleMsgDownLoadStopped(_in_ XMSG *msg) 
/*
Description: Send download stopped notification to play driver. 
Call driver registered callback with E_X1061_MONITOR_IP_DOWNLOAD_STOPPED_NFY and file size. 
Parameters: [in] msg , contains message type +monitor  index/IMPEXP handle
Return values: XSTATUS [X_OK /X_ERROR]
\*---------------------------------------------------------------------------*/	
{
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorHandleMsgDownLoadStopped");

	XSTATUS stat 		= X_OK;			
	XI64 currentSize;
	XUSHORT index=IMPEXP_MONITOR_ILLEGAL_ENTRY;	
	XCHAR	file_byte[50];

	index = (XUSHORT)msg->IMPEXP_MSG_MONITOR_INDEX;			
	XDEBUG_TRACE2_1("monitor index:%d\n",index);
		
	stat = ImpexpMonitorValidateMonitorID(index);
	XERR_OK_GO(stat);								

	stat=IMPEXP_GetFileSizeBytes(monitordata[index].monitor_handle.filename,&currentSize);

	sprintf(file_byte, "%s", XI64ToChar(&currentSize));
	
	XDEBUG_TRACE1_1("current byte count :%s\n", file_byte);
	
	if(monitordata[index].is_Active ==XTRUE)
	{				
		/* callback to playdriver with E_X1061_MONITOR_IP_DOWNLOAD_STOPPED_NFY */
		monitordata[index].monitor_handle.callback(monitordata[index].monitor_handle.filename,E_X1061_MONITOR_IP_DOWNLOAD_STOPPED_NFY,&currentSize,monitordata[index].userdata);
	}

	if(XTRUE == ImpexpMonitorIsConnected(index))
		ImpexpMonitorCTMDisconnect(index);	
				
	XDEBUG_EXIT_POINT;
	XDEBUG_TRACE1_1("End. stat:0x%x",stat);	
	return stat;
}
#endif

PUBFUNC XSTATUS IMPEXPMONITOR_ReceiveMessage(_in_ XMSG *msg)
/*
Description:Receives messages from the control task dispatcher	
Parameters:		msg - The message.	
Returns:
		X_OK - If all went well.
		Other #XSTATUS value if an error occurred.	
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("IMPEXPMONITOR_ReceiveMessage");
	
	XSTATUS stat = X_OK;
	
	XDEBUG_TRACE1_1("msg type:%s", IEType2strMsgType(msg->XTYPE));
	
		/* Dispatch message to internal handling functions, according to type. */
		switch (msg->XTYPE) {		
		case E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_STARTED:
			stat = ImpexpMonitorHandleMsgDownLoadStarted(msg);
			XERR_OK_GO(stat);
			break;
					
		case E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_PROGRESS:
			stat = ImpexpMonitorHandleMsgDownLoadProgress(msg);
			XERR_OK_GO(stat);
			break;
					
		case E_IMPEXP_MSG_TYPE_MONITOR_REGISTER:
			stat = ImpexpMonitorHandleMsgMonitorRegister(msg);
			XERR_OK_GO(stat);
			break;
					
		case E_IMPEXP_MSG_TYPE_MONITOR_UNREGISTER:
			stat = ImpexpMonitorHandleMsgMonitorUnRegister(msg);
			XERR_OK_GO(stat);
			break;
					
		case E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_STOPPED:
			XDEBUG_WARN1_0("stop event is not expected as monitor disconnected by IMPEXPMONITOR_DownloadStop");
			break;
			
		default:
			XDEBUG_ASSERT_ZERO("IMPEXPMONITOR: unsupported message");
			stat = X_ERROR;
			XERR_OK_GO(stat);
			break;
		}
	
		XDEBUG_EXIT_POINT;
		return stat;	
}

PUBFUNC void IMPEXPMONITOR_DownloadStop(_in_ IMPEXP_HANDLE handle)
/*
Description:
	this function wil handle download suspend case like due to netwrok errors or manual stop.	
Parameters:
	handle - impexp handle for downloading event.	
Returns:	
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("IMPEXPMONITOR_DownloadStop");

	XSTATUS stat 		= X_OK;
	XSTATUS lockStat 	= X_ERROR;
	int length,isDiff;
	XUSHORT i;
	IMPEXP_CONT_INFO contInfo;	

	lockStat = ImpexpMonitorLock();
	XERR_OK_AB_PRINT(lockStat);

	XDEBUG_TRACE2_1("handle:0x%x", handle);
	
	if (handle == IMPEXP_HANDLE_ILLEGAL){
		stat=IMPEXP_ERR_INVALID_HANDLE;
		XERR_OK_GO(stat);
	}
		
	stat= IMPEXP_CONT_GetDownloadInfo(handle,&contInfo);
	XERR_OK_GO(stat);								
	
	for(i=0;i<IMPEXP_MONITOR_MAX;i++){			

		/*handle only active registered request*/
		if(monitordata[i].is_Active == XTRUE)
		{
			length=strlen(monitordata[i].monitor_handle.filename);
				
			if((monitordata[i].monitor_handle.callback!=XNULL)&&(length != 0))
			{
				isDiff=XSTRING_stricmp(monitordata[i].monitor_handle.filename,contInfo.fullPath);
					
				if (isDiff == 0)
				{
					/* callback to playdriver with E_X1061_MONITOR_IP_DOWNLOAD_STOPPED_NFY */
					monitordata[i].monitor_handle.callback(monitordata[i].monitor_handle.filename,E_X1061_MONITOR_IP_DOWNLOAD_STOPPED_NFY,&contInfo.appendPoint,monitordata[i].userdata);
	
					if(XTRUE == ImpexpMonitorIsConnected(i))
						ImpexpMonitorCTMDisconnect(i);	
						XDEBUG_TRACE2_1("download stopped for monitor index =[%d] \n",i);
				}
			}
		}	
	}
	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpMonitorUnLock();				
		if (stat == X_OK) {
			stat = lockStat;
		}
	}	

	XDEBUG_TRACE1_1("End. stat:0x%x",stat);
	return;
}

PUBFUNC XSTATUS IMPEXPMONITOR_DownloadStarted(_in_ IMPEXP_HANDLE handle)
/*
Description:
	this function will post download start message to impexp receiver function.	
Parameters:
	handle - impexp handle of downloading event.	
Returns:	
\*---------------------------------------------------------------------------*/
{	
	XDEBUG_DEFINE_FUNC_INFO("IMPEXPMONITOR_DownloadStarted");
	XMSG msg;
	XSTATUS stat 		= X_OK;
	XSTATUS lockStat 	= X_ERROR;	

	lockStat = ImpexpMonitorLock();
	XERR_OK_AB_PRINT(lockStat);

	XDEBUG_TRACE2_1("handle:0x%x", handle);	
	
	msg.XCLASS = IMPEXP_MSG_CLASS;
	msg.XTYPE = E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_STARTED;
	msg.IMPEXP_MSG_HANDLE = (IMPEXP_HANDLE)handle;			
	stat = IMPEXP_SendMessage(&msg);			
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpMonitorUnLock();				
		if (stat == X_OK) {
			stat = lockStat;
		}
	}	

	XDEBUG_TRACE1_1("End. stat:0x%x",stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpMonitorLock(void) {
	
	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorLock");

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;
	
	osStat = X_NDS_OS_RequestSemaphore(ImpexpMonitorSemaphore);
	
	XDEBUG_TRACE2_1("lock stat:%d",osStat); 

	if(osStat!=X_NDS_OS_STATUS_OK){
		stat = X_ERROR;	
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS ImpexpMonitorUnLock(void) {

	XDEBUG_DEFINE_FUNC_INFO("ImpexpMonitorUnLock");

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;
	
	osStat = X_NDS_OS_ReleaseSemaphore(ImpexpMonitorSemaphore);
	
	XDEBUG_TRACE2_1("unlock stat:%d",osStat); 

	if(osStat!=X_NDS_OS_STATUS_OK){
		stat = X_ERROR; 
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}
